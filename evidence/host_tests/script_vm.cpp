// host-test: src/game/script/script_vm.cpp src/game/script/Properties.cpp src/game/script/script_item_list.cpp src/game/script/min_u32.cpp src/lib/nitro/VEC_Add.c src/lib/nitro/VEC_Mag.c
/* script_vm.cpp: the script machine (docs/systems/script-vm.md): the loader, every opcode, the end of a script by
 * its end opcode, a command, a division by zero or an unknown opcode, the operand stack's bounds, the switch
 * that finds no case and its unchecked table index, a segment longer than the player's buffer; the props a script
 * places (Properties) and its object list (ScriptItemList). Built against the real SDK headers. The game's own
 * scripts in the running game: evidence/sessions/, session script-vm. */
#include "host_check.hpp"
#include "host_sdk.hpp"

#include <cstdlib>
#include <cstring>

#include "common/heap.h"
#include "game/script/Properties.hpp"
#include "game/script/script_item_list.hpp"
#include "game/script/min_u32.hpp"
#include "game/script/script_vm.hpp"
#include "system/sprite/cell.hpp"

// ---------------------------------------------------------------------------------------------------------------------
// The other systems the files call: the heap, the object pools and the cells. The widget list is not here: the rows
// are hidden before every update (a shown row's cell goes into it, which a session in the emulator checks)
// ---------------------------------------------------------------------------------------------------------------------

void *operator new(size_t size, const char *)
{
    return std::malloc(size);
}

void operator delete(void *p) noexcept
{
    std::free(p);
}

void operator delete(void *p, size_t) noexcept
{
    std::free(p);
}

ObjectNode::ObjectNode() {}
ObjectNode::~ObjectNode() {}

namespace {
int g_cells_made, g_cells_released;
char g_last_tiles[0x20]; // the paths are the caller's locals: kept by copy
alignas(8) unsigned char g_cells[8][sizeof(Cell)];
} // namespace

Cell *cell_create_files(const char *chr_path, const char *, const char *, const char *, short, short)
{
    std::strncpy(g_last_tiles, chr_path, sizeof(g_last_tiles) - 1);
    return reinterpret_cast<Cell *>(g_cells[g_cells_made++ % 8]);
}

void Cell::release(Cell *, int)
{
    g_cells_released++;
}

void Cell::draw_flags_clear(u16) {}

int Cell::set_world_position(VecFx32 *)
{
    return 0;
}

namespace {

/* A byte buffer (MSL's vector does not build with the host compiler). */
struct Bytes {
    u8 bytes[1024] = {}; // zero past the end, as the player's cleared buffer is
    int n = 0;

    void push_back(u8 b)
    {
        bytes[n++] = b;
    }
    void append(const Bytes &other)
    {
        for (int i = 0; i < other.n; i++)
            push_back(other.bytes[i]);
    }
    void append(const char *text, int count)
    {
        for (int i = 0; i < count; i++)
            push_back((u8)text[i]);
    }
    int size() const
    {
        return n;
    }
    bool empty() const
    {
        return n == 0;
    }
    u8 *data()
    {
        return bytes;
    }
    u8 &operator[](int i)
    {
        return bytes[i];
    }
};

/* A JUMP table's case: its value and target. */
struct Case {
    s32 key;
    s32 target;
};

// ---------------------------------------------------------------------------------------------------------------------
// Scripts: a RIFF "SCR " segment around a CODE chunk (and STR / JUMP chunks when given)
// ---------------------------------------------------------------------------------------------------------------------

struct Code {
    Bytes bytes;

    Code &op(int opcode)
    {
        bytes.push_back((u8)opcode);
        return *this;
    }
    Code &op32(int opcode, s32 value)
    {
        op(opcode);
        for (int i = 0; i < 4; i++)
            bytes.push_back((u8)(value >> (8 * i)));
        return *this;
    }
    Code &push8(int value)
    {
        op(SCRIPT_OP_PUSH8);
        bytes.push_back((u8)value);
        return *this;
    }
    Code &push16(int value)
    {
        op(SCRIPT_OP_PUSH16);
        bytes.push_back((u8)value);
        bytes.push_back((u8)(value >> 8));
        return *this;
    }
    Code &push32(s32 value)
    {
        return op32(SCRIPT_OP_PUSH32, value);
    }
    int here() const
    {
        return bytes.size();
    }
};

void put32(Bytes &out, u32 value)
{
    for (int i = 0; i < 4; i++)
        out.push_back((u8)(value >> (8 * i)));
}

void chunk(Bytes &out, const char *magic, const Bytes &body)
{
    // parse moves on by the size as written, so a chunk's size covers its padding: Script.bin's chunks all start on
    // a word (parse reads their words with LDR).
    Bytes padded = body;
    while (padded.size() % 4 != 0)
        padded.push_back(0);
    out.append(magic, 4);
    put32(out, (u32)padded.size());
    out.append(padded);
}

/* The segment: "RIFF", its size (Script.bin's segments count all of their bytes, the 8 of this header too), "SCR ",
 * CODE (a word, then the code), then the JUMP chunk when given. */
Bytes segment(const Code &code, const Bytes &jump = Bytes())
{
    Bytes body;
    body.append("SCR ", 4);
    Bytes code_chunk;
    put32(code_chunk, 0x1234);
    code_chunk.append(code.bytes);
    chunk(body, "CODE", code_chunk);
    if (!jump.empty())
        chunk(body, "JUMP", jump);
    Bytes out;
    out.append("RIFF", 4);
    put32(out, (u32)body.size() + 8);
    out.append(body);
    return out;
}

/* A JUMP chunk of one table: the entry count, the offset table, then {count, default, (key, target)...}. */
Bytes jump_table(s32 default_target, const Case *cases, int count)
{
    Bytes out;
    put32(out, 1); // one table
    put32(out, 4); // its offset from the offset table
    put32(out, (u32)count);
    put32(out, (u32)default_target);
    for (int i = 0; i < count; i++) {
        put32(out, (u32)cases[i].key);
        put32(out, (u32)cases[i].target);
    }
    return out;
}

/* The machine with a command call that records what it was asked and answers as the test says. */
class TestVm : public ScriptVm
{
  public:
    int commands[8];
    int command_count = 0;
    ScriptResult answer = SCRIPT_RESULT_CONTINUE;
    int closes = 0;

    ScriptResult dispatch(ScriptCommand command) override
    {
        commands[command_count++ % 8] = (int)command;
        return answer;
    }
    void close() override
    {
        closes++;
    }
};

/* Load `bytes` (kept alive by the caller) and run one step: the state after it. */
int run(TestVm &vm, Bytes &bytes)
{
    CHECK(vm.parse(bytes.data(), 7));
    return vm.step();
}

// ---------------------------------------------------------------------------------------------------------------------
// The loader
// ---------------------------------------------------------------------------------------------------------------------

void test_parse()
{
    TestVm vm;
    CHECK(vm.get_state() == SCRIPT_VM_IDLE);
    CHECK(!vm.parse(0, 0));
    Bytes bytes = segment(Code().op(SCRIPT_OP_END));
    Bytes bad = bytes;
    bad[8] = 'X'; // "XCR "
    CHECK(!vm.parse(bad.data(), 0));
    CHECK(vm.get_state() == SCRIPT_VM_IDLE);
    // No CODE chunk: refused.
    Bytes no_code = {'R', 'I', 'F', 'F', 12, 0, 0, 0, 'S', 'C', 'R', ' ', 'J', 'U', 'M', 'P', 0, 0, 0, 0};
    CHECK(!vm.parse(no_code.data(), 0));
    // A good one clears the variables and counters and sets the machine running at pc 0.
    vm.vars[5] = 9;
    vm.stack.push(3);
    CHECK(vm.parse(bytes.data(), 7));
    CHECK(vm.get_state() == SCRIPT_VM_RUNNING);
    CHECK(vm.vars[5] == 0 && vm.stack.depth == 0 && vm.pc == 0 && vm.steps == 0 && vm.flag == 7);
    CHECK(vm.code_word == 0x1234);
    CHECK(vm.code == bytes.data() + 12 + 8 + 4);
    // The chunk loop runs while its offset is not past the size, so it reads one chunk header past the segment's
    // end: the cleared buffer's zeros there are a chunk of no kind and no size, and the loop ends.
    CHECK(vm.parse(bytes.data(), 0) && vm.jump_count == 0);
}

// ---------------------------------------------------------------------------------------------------------------------
// The opcodes
// ---------------------------------------------------------------------------------------------------------------------

/* The value a script leaves in var 0: `body` pushes it, popvar 0 stores it, end. */
int result_of(Code body)
{
    TestVm vm;
    body.op32(SCRIPT_OP_POPVAR, 0).op(SCRIPT_OP_END);
    Bytes bytes = segment(body);
    CHECK(run(vm, bytes) == SCRIPT_VM_IDLE);
    CHECK(vm.closes == 1);
    return vm.vars[0];
}

void test_arithmetic()
{
    CHECK(result_of(Code().push8(6).push8(7).op(SCRIPT_OP_MUL)) == 42);
    CHECK(result_of(Code().push8(5).push8(7).op(SCRIPT_OP_SUB)) == -2);
    CHECK(result_of(Code().push8(5).push8(7).op(SCRIPT_OP_ADD)) == 12);
    CHECK(result_of(Code().push8(-7).push8(2).op(SCRIPT_OP_DIV)) == -3); // truncates toward zero
    CHECK(result_of(Code().push8(-7).push8(2).op(SCRIPT_OP_MOD)) == -1);
    CHECK(result_of(Code().push8(5).op(SCRIPT_OP_NEG)) == -5);
    CHECK(result_of(Code().push8(5).op(SCRIPT_OP_NOT)) == 0);
    CHECK(result_of(Code().push8(0).op(SCRIPT_OP_NOT)) == 1);
    CHECK(result_of(Code().push8(5).op(SCRIPT_OP_INC)) == 6);
    CHECK(result_of(Code().push8(5).op(SCRIPT_OP_DEC)) == 4);
    CHECK(result_of(Code().push8(2).push8(3).op(SCRIPT_OP_LAND)) == 1);
    CHECK(result_of(Code().push8(2).push8(0).op(SCRIPT_OP_LAND)) == 0);
    CHECK(result_of(Code().push8(0).push8(0).op(SCRIPT_OP_LOR)) == 0);
    CHECK(result_of(Code().push8(0).push8(-1).op(SCRIPT_OP_LOR)) == 1);
    // The compare is three-way: left against right.
    CHECK(result_of(Code().push8(9).push8(3).op(SCRIPT_OP_CMP)) == 1);
    CHECK(result_of(Code().push8(3).push8(9).op(SCRIPT_OP_CMP)) == -1);
    CHECK(result_of(Code().push8(3).push8(3).op(SCRIPT_OP_CMP)) == 0);
    // The push operands are signed: 8 and 16 bits sign-extend.
    CHECK(result_of(Code().push8(0xFF)) == -1);
    CHECK(result_of(Code().push16(0x8000)) == -32768);
    CHECK(result_of(Code().push32((s32)0x80000000)) == (s32)0x80000000);
    // dup and drop.
    CHECK(result_of(Code().push8(4).op(SCRIPT_OP_DUP).op(SCRIPT_OP_MUL)) == 16);
    CHECK(result_of(Code().push8(4).push8(9).op(SCRIPT_OP_DROP)) == 4);
    // A relative operand adds base, which only parse sets (to 0): bit 7 changes nothing.
    CHECK(result_of(Code().op(SCRIPT_OP_PUSH8 | SCRIPT_OPERAND_RELATIVE).op(12)) == 12);
}

void test_variables()
{
    // setvar / addvar ...: [var, value] on the stack; the variable and the slot both take the result.
    TestVm vm;
    Code c;
    c.push8(3).push8(10).op(SCRIPT_OP_SETVAR).op(SCRIPT_OP_DROP);
    c.push8(3).push8(5).op(SCRIPT_OP_ADDVAR).op(SCRIPT_OP_DROP);
    c.push8(3).push8(2).op(SCRIPT_OP_SUBVAR).op(SCRIPT_OP_DROP);
    c.push8(3).push8(4).op(SCRIPT_OP_MULVAR).op(SCRIPT_OP_DROP);
    c.push8(3).push8(5).op(SCRIPT_OP_DIVVAR);       // leaves 10 on the stack
    c.op32(SCRIPT_OP_POPVAR, 7);                      // var 7 = 10
    c.push8(3).push8(4).op(SCRIPT_OP_MODVAR).op(SCRIPT_OP_DROP);
    c.op32(SCRIPT_OP_PUSHVAR, 3).op32(SCRIPT_OP_POPVAR, 8).op(SCRIPT_OP_END);
    Bytes bytes = segment(c);
    CHECK(run(vm, bytes) == SCRIPT_VM_IDLE);
    CHECK(vm.vars[3] == 2);  // ((10 + 5 - 2) * 4) / 5 % 4
    CHECK(vm.vars[7] == 10);
    CHECK(vm.vars[8] == 2);
    CHECK(vm.stack.depth == 0);
}

void test_jumps()
{
    // Each conditional jump tests the value on top and pops it; taken, pc goes to the target.
    struct {
        int op;
        int value;
        bool taken;
    } rows[] = {
        {SCRIPT_OP_JLT, -1, true}, {SCRIPT_OP_JLT, 0, false}, {SCRIPT_OP_JLE, 0, true}, {SCRIPT_OP_JLE, 1, false},
        {SCRIPT_OP_JEQ, 0, true},  {SCRIPT_OP_JEQ, 2, false}, {SCRIPT_OP_JNE, 2, true}, {SCRIPT_OP_JNE, 0, false},
        {SCRIPT_OP_JGE, 0, true},  {SCRIPT_OP_JGE, -1, false}, {SCRIPT_OP_JGT, 1, true}, {SCRIPT_OP_JGT, 0, false},
    };
    for (auto &r : rows) {
        // push value; jcc L; push 1; popvar 0; end; L: push 2; popvar 0; end
        Code c;
        c.push8(r.value);
        int at = c.here();
        c.op32(r.op, 0);
        c.push8(1).op32(SCRIPT_OP_POPVAR, 0).op(SCRIPT_OP_END);
        int target = c.here();
        c.push8(2).op32(SCRIPT_OP_POPVAR, 0).op(SCRIPT_OP_END);
        for (int i = 0; i < 4; i++)
            c.bytes[at + 1 + i] = (u8)(target >> (8 * i));
        TestVm vm;
        Bytes bytes = segment(c);
        CHECK(run(vm, bytes) == SCRIPT_VM_IDLE);
        CHECK(vm.vars[0] == (r.taken ? 2 : 1));
        CHECK(vm.stack.depth == 0);
    }
    // jmp: over a store.
    Code j;
    j.op32(SCRIPT_OP_JMP, 12);                   // 0..4
    j.push8(1).op32(SCRIPT_OP_POPVAR, 0);        // 5..11: skipped
    j.op(SCRIPT_OP_END);                         // 12
    TestVm jv;
    Bytes jbytes = segment(j);
    CHECK(run(jv, jbytes) == SCRIPT_VM_IDLE && jv.vars[0] == 0 && jv.steps == 2);
    // The jump through the stack.
    TestVm vm;
    Code d;
    d.push8(9);                                  // 0..1: the target
    d.op(SCRIPT_OP_JMPSTACK);                    // 2
    d.push8(1).op(SCRIPT_OP_END);                // 3..5: skipped
    d.op(SCRIPT_OP_NOP).op(SCRIPT_OP_NOP).op(SCRIPT_OP_NOP);      // 6..8
    d.push8(7).op32(SCRIPT_OP_POPVAR, 0).op(SCRIPT_OP_END);       // 9
    Bytes bytes = segment(d);
    CHECK(run(vm, bytes) == SCRIPT_VM_IDLE);
    CHECK(vm.vars[0] == 7 && vm.stack.depth == 0);
}

void test_switch()
{
    // switch 0 on the value popped: a case's target, else the default.
    auto play = [](int value, s32 default_target, int *pc_after) {
        Code c;
        c.push8(value);                          // 0..1
        c.op32(SCRIPT_OP_SWITCH, 0);             // 2..6
        c.push8(1).op32(SCRIPT_OP_POPVAR, 0).op(SCRIPT_OP_END);   // 7: fall through (never in a good script)
        c.push8(2).op32(SCRIPT_OP_POPVAR, 0).op(SCRIPT_OP_END);   // 15: case 5
        c.push8(3).op32(SCRIPT_OP_POPVAR, 0).op(SCRIPT_OP_END);   // 23: case 9
        c.push8(4).op32(SCRIPT_OP_POPVAR, 0).op(SCRIPT_OP_END);   // 31: the default
        static const Case cases[] = {{5, 15}, {9, 23}};
        Bytes bytes = segment(c, jump_table(default_target, cases, 2));
        TestVm vm;
        CHECK(vm.parse(bytes.data(), 0));
        CHECK(vm.jump_count == 1);
        CHECK(vm.execute() == SCRIPT_RESULT_CONTINUE); // push
        CHECK(vm.execute() == SCRIPT_RESULT_CONTINUE); // switch
        *pc_after = vm.pc;
        return vm.stack.depth;
    };
    int pc;
    CHECK(play(5, 31, &pc) == 0 && pc == 15);
    CHECK(play(9, 31, &pc) == 0 && pc == 23);
    CHECK(play(7, 31, &pc) == 0 && pc == 31);
    // No default (0xFFFFFFFF, not positive) and no case: pc stays on the switch, the value is gone (the BUG in
    // ScriptVm::execute: the next step runs the switch again on whatever lies below).
    CHECK(play(7, -1, &pc) == 0 && pc == 2);
    CHECK(play(7, 0, &pc) == 0 && pc == 2);
}

/* The switch's operand indexes the JUMP chunk's offset table with no check against its count, and a segment
 * without a JUMP chunk switches through the table the previous script left. */
void test_switch_table_index()
{
    Code c;
    c.push8(5);                              // 0..1
    c.op32(SCRIPT_OP_SWITCH, 1);             // 2..6: table 1
    c.push8(1).op32(SCRIPT_OP_POPVAR, 0).op(SCRIPT_OP_END);   // 7
    c.push8(2).op32(SCRIPT_OP_POPVAR, 0).op(SCRIPT_OP_END);   // 15: table 0's case 5
    c.push8(3).op32(SCRIPT_OP_POPVAR, 0).op(SCRIPT_OP_END);   // 23: table 1's case 5
    // A JUMP chunk whose count says one table, with a second table's offset after the first's.
    Bytes jump;
    put32(jump, 1);             // the count
    put32(jump, 8);             // table 0, after two offset words
    put32(jump, 8 + 16);        // table 1, past the count
    put32(jump, 1);
    put32(jump, (u32)-1);
    put32(jump, 5);
    put32(jump, 15);
    put32(jump, 1);
    put32(jump, (u32)-1);
    put32(jump, 5);
    put32(jump, 23);
    Bytes with_jump = segment(c, jump);
    TestVm vm;
    CHECK(vm.parse(with_jump.data(), 0));
    CHECK(vm.jump_count == 1);
    CHECK(vm.execute() == SCRIPT_RESULT_CONTINUE); // push
    CHECK(vm.execute() == SCRIPT_RESULT_CONTINUE); // switch 1: past the count, taken all the same
    CHECK(vm.pc == 23);
    u8 *first_table = vm.jump_table;

    // The same code with no JUMP chunk: parse keeps the previous script's count and table, and the switch uses them.
    Bytes no_jump = segment(c);
    CHECK(vm.parse(no_jump.data(), 0));
    CHECK(vm.jump_count == 1);
    CHECK(vm.jump_table == first_table);
    CHECK(vm.execute() == SCRIPT_RESULT_CONTINUE);
    CHECK(vm.execute() == SCRIPT_RESULT_CONTINUE);
    CHECK(vm.pc == 23);
}

/* parse walks by the segment's own RIFF size, not by the bytes start_event read: with a segment longer than the
 * player's 19,456-byte buffer it reads chunks from whatever lies after the buffer. Here the memory after the first
 * 19,456 bytes holds a JUMP chunk, and parse takes it. */
void test_long_segment()
{
    const u32 buffer_size = 19456; // script_buffer_size (DSFarmScriptPlayer.cpp)
    const u32 code_payload = buffer_size - 12 - 8;
    static const Case cases[] = {{5, 0}};
    Bytes jump = jump_table(-1, cases, 1);
    const u32 riff_size = buffer_size + 8 + (u32)jump.size();
    static u8 data[19456 + 8 + 64 + 8] = {};
    u8 *p = data;
    std::memcpy(p, "RIFF", 4);
    std::memcpy(p + 4, &riff_size, 4);
    std::memcpy(p + 8, "SCR CODE", 8);
    std::memcpy(p + 16, &code_payload, 4);
    p[24] = SCRIPT_OP_END; // the code word at 20, the code at 24, zeros after it
    std::memcpy(p + buffer_size, "JUMP", 4);
    u32 jump_size = (u32)jump.size();
    std::memcpy(p + buffer_size + 4, &jump_size, 4);
    std::memcpy(p + buffer_size + 8, jump.data(), jump_size);
    TestVm vm;
    CHECK(vm.parse(data, 0));
    CHECK(vm.code == data + 24);
    CHECK(vm.jump_count == 1 && vm.jump_table == data + buffer_size + 8 + 4);
}

// ---------------------------------------------------------------------------------------------------------------------
// Running: what ends a script, what makes it wait
// ---------------------------------------------------------------------------------------------------------------------

void test_running()
{
    // A command's answer: continue runs on in the same step; wait returns with the script running; finish ends it.
    TestVm vm;
    Code c;
    c.op32(SCRIPT_OP_CALL, SCRIPT_CMD_WAIT_UPDATES).op32(SCRIPT_OP_CALL, 0x1E8).op(SCRIPT_OP_END);
    Bytes bytes = segment(c);
    vm.answer = SCRIPT_RESULT_WAIT;
    CHECK(run(vm, bytes) == SCRIPT_VM_RUNNING);
    CHECK(vm.command_count == 1 && vm.commands[0] == SCRIPT_CMD_WAIT_UPDATES && vm.pc == 5);
    vm.answer = SCRIPT_RESULT_FINISH;
    CHECK(vm.step() == SCRIPT_VM_IDLE);
    CHECK(vm.command_count == 2 && vm.commands[1] == 0x1E8 && vm.closes == 1);
    CHECK(vm.step() == SCRIPT_VM_IDLE && vm.command_count == 2); // an idle machine does nothing
    // An unhandled answer (-1) ends the script too.
    TestVm u;
    u.answer = SCRIPT_RESULT_UNHANDLED;
    CHECK(run(u, bytes) == SCRIPT_VM_IDLE && u.closes == 1);
    // Division by zero, in both forms, ends the script where it stands (pc on the division).
    TestVm z;
    Bytes div = segment(Code().push8(1).push8(0).op(SCRIPT_OP_DIV).op(SCRIPT_OP_END));
    CHECK(run(z, div) == SCRIPT_VM_IDLE && z.pc == 4 && z.steps == 3 && z.closes == 1);
    TestVm zv;
    Bytes modvar = segment(Code().push8(1).push8(0).op(SCRIPT_OP_MODVAR).op(SCRIPT_OP_END));
    CHECK(run(zv, modvar) == SCRIPT_VM_IDLE && zv.pc == 4);
    // An unknown opcode ends it.
    TestVm k;
    Bytes unknown = segment(Code().op(0x25).op(SCRIPT_OP_END));
    CHECK(run(k, unknown) == SCRIPT_VM_IDLE && k.pc == 0 && k.closes == 1);
    // The counters: instructions run and the deepest stack seen before one.
    TestVm s;
    Bytes deep = segment(Code().push8(1).push8(2).push8(3).op(SCRIPT_OP_ADD).op(SCRIPT_OP_ADD)
                                       .op(SCRIPT_OP_DROP).op(SCRIPT_OP_END));
    CHECK(run(s, deep) == SCRIPT_VM_IDLE);
    CHECK(s.steps == 7 && s.max_depth == 3);
}

void test_stack()
{
    // 100 entries: a push onto a full stack is dropped; a pop of an empty one keeps depth 0.
    FixedStack<int, 100> st;
    for (int i = 0; i < 101; i++)
        st.push(i);
    CHECK(st.depth == 100 && st.top() == 99);
    for (int i = 0; i < 101; i++)
        st.pop();
    CHECK(st.depth == 0);
    // In a script: 101 pushes leave 100, the last value lost.
    Code c;
    for (int i = 0; i < 101; i++)
        c.push8(i);
    c.op32(SCRIPT_OP_POPVAR, 0).op(SCRIPT_OP_END);
    TestVm vm;
    Bytes bytes = segment(c);
    CHECK(run(vm, bytes) == SCRIPT_VM_IDLE);
    CHECK(vm.vars[0] == 99 && vm.stack.depth == 99 && vm.max_depth == 100);
}

// ---------------------------------------------------------------------------------------------------------------------
// Props, the object list, min_u32
// ---------------------------------------------------------------------------------------------------------------------

void test_properties()
{
    Properties props;
    for (int i = 0; i < 4; i++)
        CHECK(props.rows[i] == 0);
    CHECK(props.free_slot() == 0);
    int a = props.add(2, FX32_ONE, 0, -FX32_ONE);
    CHECK(a == 0 && std::strcmp(g_last_tiles, "rom/properties/TURIZAO.NCBR") == 0);
    CHECK(props.rows[0]->row_flags == PROPERTY_ROW_SHOWN);
    CHECK(props.position(0).x == FX32_ONE && props.position(0).z == -FX32_ONE);
    int b = props.add(0, 0, 0, 0);
    CHECK(b == 1 && std::strcmp(g_last_tiles, "rom/properties/BIG_ROCK.NCBR") == 0);
    // Four rows; a fifth add takes row 0 again without freeing it (the BUG in Properties::add).
    CHECK(props.add(1, 0, 0, 0) == 2 && props.add(1, 0, 0, 0) == 3);
    PropertyRow *lost = props.rows[0];
    int released = g_cells_released;
    CHECK(props.add(1, 0, 0, 0) == 0 && props.rows[0] != lost && g_cells_released == released);
    delete lost; // the test's own leak check, not the game's
    // Removing frees the slot; removing an empty slot does nothing.
    props.remove(2);
    CHECK(props.rows[2] == 0 && g_cells_released == released + 1);
    props.remove(2);
    CHECK(g_cells_released == released + 1);
    CHECK(props.free_slot() == 2);
    // The speeds: 1/8, 1/4, 1/2 of a unit a frame; any other mode 0.
    CHECK(props.speed_from_mode(PROPERTY_SPEED_SLOW) == FX32_CONST(0.125));
    CHECK(props.speed_from_mode(PROPERTY_SPEED_NORMAL) == FX32_CONST(0.25));
    CHECK(props.speed_from_mode(PROPERTY_SPEED_FAST) == FX32_CONST(0.5));
    CHECK(props.speed_from_mode(7) == 0);
    // Hide every row: update() then never reaches the widget list.
    for (int i = 0; i < 4; i++)
        if (props.rows[i] != 0)
            props.set_visible(i, 0);
    CHECK((props.rows[0]->row_flags & PROPERTY_ROW_SHOWN) == 0);
    props.set_visible(0, 1);
    CHECK(props.rows[0]->row_flags == PROPERTY_ROW_SHOWN);
    props.set_visible(0, 0);
    // A move: a step per axis each update; the row snaps onto the target when no step is left.
    props.set_position(1, 0, 3 * FX32_ONE, 0);
    props.set_target(1, FX32_CONST(0.5), -FX32_CONST(0.25), PROPERTY_SPEED_NORMAL);
    CHECK(!props.is_idle(1));
    CHECK(props.rows[1]->target.y == 3 * FX32_ONE); // the height is kept
    int frames = 0;
    while (!props.is_idle(1) && frames < 100) {
        props.update();
        frames++;
    }
    CHECK(frames == 3); // two steps of 1/4 in x (one in z, then 0), then the snap
    CHECK(props.position(1).x == FX32_CONST(0.5) && props.position(1).z == -FX32_CONST(0.25));
    // Mode 7 (speed 0): the next update snaps it.
    props.set_target(1, 5 * FX32_ONE, 5 * FX32_ONE, 7);
    props.update();
    CHECK(props.is_idle(1) && props.position(1).x == 5 * FX32_ONE);
    // The step: the whole delta when shorter than the step, else the step with the delta's sign.
    CHECK(props.axis_step(10, 0, 100) == 10);
    CHECK(props.axis_step(-1000, 0, 100) == -100);
    CHECK(props.axis_step(100, 0, 100) == 100);
    props.remove_all();
    for (int i = 0; i < 4; i++)
        CHECK(props.rows[i] == 0);
}

void test_object_list()
{
    ScriptItemList list;
    FieldObject *objs[51];
    for (int i = 0; i < 51; i++)
        objs[i] = reinterpret_cast<FieldObject *>(0x1000 + i * 4);
    for (int i = 0; i < 51; i++)
        list.add(objs[i]);
    // 50 slots: the 51st is dropped.
    CHECK(list.object_at(0) == objs[0] && list.object_at(49) == objs[49]);
    bool kept = false;
    for (u32 i = 0; i < list.objects.size(); i++)
        kept |= list.objects[i] == objs[50];
    CHECK(!kept);
    // Removing something the list does not hold does nothing.
    list.remove(objs[50]);
    for (u32 i = 0; i < list.objects.size(); i++)
        list.objects[i] = 0; // the stand-in objects are not the game's: clear them before the destructor
}

void test_min()
{
    u32 a = 3, b = 5, c = 3;
    CHECK(&min_u32(a, b) == &a);
    CHECK(&min_u32(b, a) == &a);
    CHECK(&min_u32(a, c) == &c); // a tie gives the second
}

} // namespace

int main()
{
    test_parse();
    test_arithmetic();
    test_variables();
    test_jumps();
    test_switch();
    test_switch_table_index();
    test_long_segment();
    test_running();
    test_stack();
    test_properties();
    test_object_list();
    test_min();
    return host_check_report("script_vm");
}
