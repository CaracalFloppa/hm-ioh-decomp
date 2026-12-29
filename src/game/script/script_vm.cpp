/* script_vm.cpp: the script VM ScriptVm, DSFarmScriptPlayer's base (game/script/script_vm.hpp): its
 * constructor and destructors, the script loader parse, step, the operand readers and the
 * interpreter execute, with the operand stack's inline members (FixedStack) and the JUMP-table
 * search (a lower_bound). The engine is Friends of Mineral Town's (docs/systems/script-vm.md). */
#include "game/script/script_vm.hpp"

#include <string.h>

// --------------------
// TYPES
// --------------------

/* The JUMP-table search's comparison: an entry before the value. */
struct ScriptJumpKeyLess {
    bool operator()(const ScriptJumpEntry &entry, int key)
    {
        return entry.key < key;
    }
};

// --------------------
// FUNCTIONS
// --------------------

/* The first entry in [first, last) not ordered before value (MSL's std::lower_bound). */
template <class Iter, class T, class Compare>
Iter lower_bound(Iter first, Iter last, const T &value, Compare comp)
{
    s32 count = last - first;
    while (count > 0) {
        s32 half = count / 2;
        Iter middle = first + half;
        if (comp(*middle, value)) {
            first = middle + 1;
            count -= half + 1;
        } else {
            count = half;
        }
    }
    return first;
}

ScriptVm::ScriptVm() : state(SCRIPT_VM_IDLE)
{
}

ScriptVm::~ScriptVm()
{
}

/* A RIFF header and a chunk header, read byte-wise (the segment need not be word-aligned). */
struct ScriptRiffHead {
    char riff[4];
    u8 size[4];
    char form[4];
};

struct ScriptChunkHead {
    char magic[4];
    u8 size[4];
};

bool ScriptVm::parse(u8 *data, u32 flag)
{
    u32 off = 0;

    if (data == 0)
        return false;

    ScriptRiffHead head;
    memcpy(&head, data, sizeof(ScriptRiffHead));
    off += sizeof(ScriptRiffHead);

    if (head.riff[0] != 'R' || head.riff[1] != 'I' || head.riff[2] != 'F' || head.riff[3] != 'F' ||
        head.form[0] != 'S' || head.form[1] != 'C' || head.form[2] != 'R' || head.form[3] != ' ')
        return false;

    u32 riff_size = *(u32 *)head.size;
    code = 0;

    while (off <= riff_size) {
        ScriptChunkHead chunk;
        memcpy(&chunk, data + off, sizeof(ScriptChunkHead));
        off += sizeof(ScriptChunkHead);

        if (chunk.magic[0] == 'C' && chunk.magic[1] == 'O' && chunk.magic[2] == 'D' &&
            chunk.magic[3] == 'E') {
            pc = 0;
            code_word = *(u32 *)(data + off);
            code = data + off + sizeof(u32);
        } else if (chunk.magic[0] == 'S' && chunk.magic[1] == 'T' && chunk.magic[2] == 'R' &&
                   chunk.magic[3] == ' ') {
            u32 table = off + sizeof(u32);
            str_count = *(u32 *)(data + off);
            str_table = data + table;
            str_data = data + table + str_count * sizeof(u32);
        } else if (chunk.magic[0] == 'J' && chunk.magic[1] == 'U' && chunk.magic[2] == 'M' &&
                   chunk.magic[3] == 'P') {
            jump_count = *(u32 *)(data + off);
            jump_table = data + off + sizeof(u32);
        }

        off += *(u32 *)chunk.size;
    }

    if (code == 0)
        return false;

    stack.depth = 0;
    base = 0;
    memset(vars, 0, sizeof(vars));
    this->flag = flag;
    steps = 0;
    max_depth = 0;
    unk_360 = 0;
    unk_364 = 0;
    state = SCRIPT_VM_RUNNING;
    return true;
}

ScriptVmState ScriptVm::step()
{
    if (state != SCRIPT_VM_IDLE) {
        switch (state) {
        case SCRIPT_VM_RUNNING:
            int result = SCRIPT_RESULT_CONTINUE;
            while (result == SCRIPT_RESULT_CONTINUE) {
                result = execute();
                switch (result) {
                case SCRIPT_RESULT_FINISH:
                    finish();
                    break;
                case SCRIPT_RESULT_UNHANDLED:
                    finish();
                    break;
                case SCRIPT_RESULT_DIVIDE_BY_ZERO:
                    finish();
                    break;
                case SCRIPT_RESULT_UNK_MINUS_3:
                    finish();
                    break;
                }
            }
            break;
        }
    }
    return state;
}

ScriptVmState ScriptVm::get_state()
{
    return state;
}

int ScriptVm::opcode()
{
    return code[pc] & SCRIPT_OPCODE_MASK;
}

bool ScriptVm::operand_is_relative()
{
    return (code[pc] & SCRIPT_OPERAND_RELATIVE) != 0;
}

int ScriptVm::operand32()
{
    bool relative = operand_is_relative();
    int value = code[pc + 1] | (code[pc + 2] << 8) | (code[pc + 3] << 16) | (code[pc + 4] << 24);

    if (relative)
        value += base;
    return value;
}

int ScriptVm::operand16()
{
    bool relative = operand_is_relative();
    int value = (short)(code[pc + 1] | (code[pc + 2] << 8));

    if (relative)
        value += base;
    return value;
}

int ScriptVm::operand8()
{
    bool relative = operand_is_relative();
    int value = (s8)code[pc + 1];

    if (relative)
        value += base;
    return value;
}

void ScriptVm::finish()
{
    state = SCRIPT_VM_IDLE;
    close();
}

void ScriptVm::close()
{
}

ScriptResult ScriptVm::execute()
{
    int op_code = opcode();

    steps++;
    if (stack.depth > max_depth) {
        max_depth = stack.depth;
    }
    switch (op_code) {
    case SCRIPT_OP_NOP:
        pc += 1;
        break;
    case SCRIPT_OP_SETVAR: {
        int value = stack.top();
        stack.pop();
        int &slot = stack.top();
        int var = slot;
        vars[var] = slot = value;
        pc += 1;
        break;
    }
    case SCRIPT_OP_ADDVAR: {
        int value = stack.top();
        stack.pop();
        int &slot = stack.top();
        int var = slot;
        int result = vars[var] + value;
        vars[var] = slot = result;
        pc += 1;
        break;
    }
    case SCRIPT_OP_SUBVAR: {
        int value = stack.top();
        stack.pop();
        int &slot = stack.top();
        int var = slot;
        int result = vars[var] - value;
        vars[var] = slot = result;
        pc += 1;
        break;
    }
    case SCRIPT_OP_MULVAR: {
        int value = stack.top();
        stack.pop();
        int &slot = stack.top();
        int var = slot;
        int result = vars[var] * value;
        vars[var] = slot = result;
        pc += 1;
        break;
    }
    case SCRIPT_OP_DIVVAR: {
        int value = stack.top();
        stack.pop();
        int &slot = stack.top();
        int var = slot;
        if (value == 0)
            return SCRIPT_RESULT_DIVIDE_BY_ZERO;
        int result = vars[var] / value;
        vars[var] = slot = result;
        pc += 1;
        break;
    }
    case SCRIPT_OP_MODVAR: {
        int value = stack.top();
        stack.pop();
        int &slot = stack.top();
        int var = slot;
        if (value == 0)
            return SCRIPT_RESULT_DIVIDE_BY_ZERO;
        int result = vars[var] % value;
        vars[var] = slot = result;
        pc += 1;
        break;
    }
    case SCRIPT_OP_ADD: {
        int value = stack.top();
        stack.pop();
        stack.top() = stack.top() + value;
        pc += 1;
        break;
    }
    case SCRIPT_OP_SUB: {
        int value = stack.top();
        stack.pop();
        stack.top() = stack.top() - value;
        pc += 1;
        break;
    }
    case SCRIPT_OP_MUL: {
        int value = stack.top();
        stack.pop();
        stack.top() = stack.top() * value;
        pc += 1;
        break;
    }
    case SCRIPT_OP_DIV: {
        int value = stack.top();
        stack.pop();
        if (value == 0)
            return SCRIPT_RESULT_DIVIDE_BY_ZERO;
        stack.top() = stack.top() / value;
        pc += 1;
        break;
    }
    case SCRIPT_OP_MOD: {
        int value = stack.top();
        stack.pop();
        if (value == 0)
            return SCRIPT_RESULT_DIVIDE_BY_ZERO;
        stack.top() = stack.top() % value;
        pc += 1;
        break;
    }
    case SCRIPT_OP_LAND: {
        int value = stack.top();
        stack.pop();
        int result = 0;
        int &slot = stack.top();
        if (slot != 0 && value != 0)
            result = 1;
        slot = result;
        pc += 1;
        break;
    }
    case SCRIPT_OP_LOR: {
        int value = stack.top();
        stack.pop();
        int result = 1;
        int &slot = stack.top();
        if (slot == 0 && value == 0)
            result = 0;
        slot = result;
        pc += 1;
        break;
    }
    case SCRIPT_OP_INC:
        stack.top()++;
        pc += 1;
        break;
    case SCRIPT_OP_DEC:
        stack.top()--;
        pc += 1;
        break;
    case SCRIPT_OP_NEG: {
        int &slot = stack.top();
        slot = -slot;
        pc += 1;
        break;
    }
    case SCRIPT_OP_NOT: {
        int &slot = stack.top();
        slot = !slot;
        pc += 1;
        break;
    }
    /* No range check on var here, in POPVAR or the *VAR opcodes: an index past 99 or below 0
     * reads and writes the VM's own fields. */
    case SCRIPT_OP_PUSHVAR: {
        int var = operand32();
        stack.push(vars[var]);
        pc += SCRIPT_INSN_OP32_SIZE;
        break;
    }
    case SCRIPT_OP_POPVAR: {
        int var = operand32();
        vars[var] = stack.top();
        stack.pop();
        pc += SCRIPT_INSN_OP32_SIZE;
        break;
    }
    case SCRIPT_OP_DUP: {
        int value = stack.top();
        stack.push(value);
        pc += 1;
        break;
    }
    case SCRIPT_OP_DROP:
        stack.pop();
        pc += 1;
        break;
    case SCRIPT_OP_PUSH32: {
        int value = operand32();
        stack.push(value);
        pc += SCRIPT_INSN_OP32_SIZE;
        break;
    }
    case SCRIPT_OP_PUSH16: {
        int value = operand16();
        stack.push(value);
        pc += SCRIPT_INSN_OP16_SIZE;
        break;
    }
    case SCRIPT_OP_PUSH8: {
        int value = operand8();
        stack.push(value);
        pc += SCRIPT_INSN_OP8_SIZE;
        break;
    }
    case SCRIPT_OP_CMP: {
        int right = stack.top();
        stack.pop();
        int left = stack.top();
        stack.pop();
        if (left > right)
            stack.push(1);
        else if (left < right)
            stack.push(-1);
        else
            stack.push(0);
        pc += 1;
        break;
    }
    case SCRIPT_OP_JMP:
        pc = operand32();
        break;
    case SCRIPT_OP_JLT: {
        int target = operand32();
        pc += SCRIPT_INSN_OP32_SIZE;
        if (stack.top() < 0)
            pc = target;
        stack.pop();
        break;
    }
    case SCRIPT_OP_JLE: {
        int target = operand32();
        pc += SCRIPT_INSN_OP32_SIZE;
        if (stack.top() <= 0)
            pc = target;
        stack.pop();
        break;
    }
    case SCRIPT_OP_JEQ: {
        int target = operand32();
        pc += SCRIPT_INSN_OP32_SIZE;
        if (stack.top() == 0)
            pc = target;
        stack.pop();
        break;
    }
    case SCRIPT_OP_JNE: {
        int target = operand32();
        pc += SCRIPT_INSN_OP32_SIZE;
        if (stack.top() != 0)
            pc = target;
        stack.pop();
        break;
    }
    case SCRIPT_OP_JGE: {
        int target = operand32();
        pc += SCRIPT_INSN_OP32_SIZE;
        if (stack.top() >= 0)
            pc = target;
        stack.pop();
        break;
    }
    case SCRIPT_OP_JGT: {
        int target = operand32();
        pc += SCRIPT_INSN_OP32_SIZE;
        if (stack.top() > 0)
            pc = target;
        stack.pop();
        break;
    }
    case SCRIPT_OP_JMPSTACK:
        pc = stack.top();
        stack.pop();
        break;
    case SCRIPT_OP_END:
        finish();
        pc += 1;
        return SCRIPT_RESULT_WAIT;
    case SCRIPT_OP_CALL: {
        int command = operand32();
        pc += SCRIPT_INSN_OP32_SIZE;
        return dispatch((ScriptCommand)command);
    }
    case SCRIPT_OP_SWITCH: {
        int index = operand32();
        ScriptJumpTable *table = (ScriptJumpTable *)(jump_table + ((u32 *)jump_table)[index]);
        ScriptJumpEntry *first = table->entries;
        ScriptJumpEntry *last = first + table->count;
        int value = stack.top();
        stack.pop();
        /* A binary search: a JUMP table's cases must be sorted by key, or some are never found. */
        ScriptJumpEntry *entry = lower_bound(first, last, value, ScriptJumpKeyLess());
        /* BUG: a value that matches no case, in a switch without a default, leaves pc on the
         * switch: it runs again on the next value down the stack and, once the stack is empty,
         * loops forever and the game freezes. Every shipped switch without a default only sees
         * values it has cases for. */
        if (entry != last && entry->key == value) {
            pc = entry->target;
        } else if (table->default_target > 0) {
            pc = table->default_target;
        }
        break;
    }
    default:
        return SCRIPT_RESULT_UNHANDLED;
    }
    return SCRIPT_RESULT_CONTINUE;
}
