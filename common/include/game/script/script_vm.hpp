/* script_vm.hpp: the script VM ScriptVm, the base class of the script player DSFarmScriptPlayer. It
 * runs the bytecode of a RIFF "SCR " script (its CODE, STR and JUMP chunks): an expression stack
 * machine with 100 variables whose SCRIPT_OP_CALL calls the subclass's dispatch(). The engine is
 * Friends of Mineral Town's. */
#ifndef IOH_SCRIPT_VM_HPP
#define IOH_SCRIPT_VM_HPP

#include "common/types.h"

#include "game/script/script_commands.hpp"

/* A code byte: the opcode in its low 7 bits, and bit 7 set when the operand is relative
 * (operand_is_relative). */
#define SCRIPT_OPCODE_MASK 0x7F
#define SCRIPT_OPERAND_RELATIVE 0x80
/* An instruction's length in code bytes: the code byte and its operand (operand8, operand16,
 * operand32). */
#define SCRIPT_INSN_OP8_SIZE 2
#define SCRIPT_INSN_OP16_SIZE 3
#define SCRIPT_INSN_OP32_SIZE 5

/* ScriptVm::execute's opcodes (the code byte's low 7 bits). The ..VAR ops take a value from the
 * top of the stack and a variable's number under it, and leave the result; the binary ops leave
 * (under op top); the J.. ops but JMP pop the word they test against 0. */
enum ScriptOpcode {
    SCRIPT_OP_NOP = 0x00,
    SCRIPT_OP_SETVAR = 0x01,
    SCRIPT_OP_ADDVAR = 0x02,
    SCRIPT_OP_SUBVAR = 0x03,
    SCRIPT_OP_MULVAR = 0x04,
    SCRIPT_OP_DIVVAR = 0x05,
    SCRIPT_OP_MODVAR = 0x06,
    SCRIPT_OP_ADD = 0x07,
    SCRIPT_OP_SUB = 0x08,
    SCRIPT_OP_MUL = 0x09,
    SCRIPT_OP_DIV = 0x0A,
    SCRIPT_OP_MOD = 0x0B,
    SCRIPT_OP_LAND = 0x0C,
    SCRIPT_OP_LOR = 0x0D,
    SCRIPT_OP_INC = 0x0E,
    SCRIPT_OP_DEC = 0x0F,
    SCRIPT_OP_NEG = 0x10,
    SCRIPT_OP_NOT = 0x11,
    SCRIPT_OP_CMP = 0x12, /* -1, 0 or 1: under against top */
    SCRIPT_OP_PUSHVAR = 0x13,
    SCRIPT_OP_POPVAR = 0x14,
    SCRIPT_OP_DUP = 0x15,  /* push the top again */
    SCRIPT_OP_DROP = 0x16, /* pop the top */
    SCRIPT_OP_PUSH32 = 0x17,
    SCRIPT_OP_JMP = 0x18,
    SCRIPT_OP_JLT = 0x19,
    SCRIPT_OP_JLE = 0x1A,
    SCRIPT_OP_JEQ = 0x1B,
    SCRIPT_OP_JNE = 0x1C,
    SCRIPT_OP_JGE = 0x1D,
    SCRIPT_OP_JGT = 0x1E,
    SCRIPT_OP_JMPSTACK = 0x1F, /* jump to the offset on top of the stack */
    SCRIPT_OP_END = 0x20,
    SCRIPT_OP_CALL = 0x21, /* run a ScriptCommand */
    SCRIPT_OP_PUSH16 = 0x22,
    SCRIPT_OP_PUSH8 = 0x23,
    /* jump by a table of the JUMP chunk; the operand is the table's number */
    SCRIPT_OP_SWITCH = 0x24,
};

/* What a script instruction or command returns (ScriptVm::execute, the dispatch() commands);
 * ScriptVm::step runs instructions while they return CONTINUE and finishes the script on FINISH or
 * an error. */
enum ScriptResult {
    /* nothing in the game returns it; step() finishes the script on it */
    SCRIPT_RESULT_UNK_MINUS_3 = -3,
    SCRIPT_RESULT_DIVIDE_BY_ZERO = -2, /* a div / mod opcode's divisor is 0 */
    /* not this command group's (FieldScene::dispatch tries the next); an unknown opcode (an
     * unknown command is skipped: DSFarmScriptPlayer::dispatch returns CONTINUE) */
    SCRIPT_RESULT_UNHANDLED = -1,
    SCRIPT_RESULT_CONTINUE = 0, /* run the next instruction in this update */
    SCRIPT_RESULT_WAIT = 1,     /* go on in the field's next update */
    SCRIPT_RESULT_FINISH = 2,   /* the script ends (the scene leaves the field, ..) */
};

/* One entry of a JUMP chunk table (SCRIPT_OP_SWITCH): the case value and its code offset. */
struct ScriptJumpEntry {
    s32 key;
    s32 target;
};

/* One JUMP-chunk table (SCRIPT_OP_SWITCH): the case count, the default target (none when not
 * positive) and the cases sorted by key. */
struct ScriptJumpTable {
    u32 count;
    s32 default_target;
    ScriptJumpEntry entries[1];
};

/* The VM's operand stack. top() of an empty stack reads entries[-1]; pop() of an empty stack and
 * push() onto a full one do nothing. */
class ScriptStack
{
  public:
    ScriptStack() : depth(0)
    {
    }
    virtual ~ScriptStack()
    {
    }
    int &top()
    {
        return entries[depth - 1];
    }
    void pop()
    {
        if (depth != 0) {
            depth--;
        }
    }
    void push(const int &value)
    {
        if (depth < ARRAY_COUNT(entries)) {
            entries[depth++] = value;
        }
    }

    int entries[100];
    u32 depth;
};
IOH_CHECK_SIZE(ScriptStack, 0x198);

/* ScriptVm::state: whether a script runs. */
enum ScriptVmState {
    SCRIPT_VM_IDLE,
    SCRIPT_VM_RUNNING,
};

/* The script VM. parse() loads a script and sets SCRIPT_VM_RUNNING; step() runs execute() until it
 * returns non-zero, and finish() ends the script (SCRIPT_VM_IDLE, close()). */
class ScriptVm
{
  public:
    ScriptVm();
    virtual ~ScriptVm();
    virtual void close();                                     /* empty */
    virtual int step();                                       /* the ScriptVmState after the run */
    virtual ScriptResult dispatch(ScriptCommand command) = 0; /* SCRIPT_OP_CALL's command */

    /* Take the RIFF "SCR " segment at data (its CODE, STR and JUMP chunks); 0 when it
     * is not one or has no CODE chunk, else reset the run state and return 1. */
    bool parse(u8 *data, u32 flag);
    int get_state();            /* a ScriptVmState */
    int opcode();               /* code[pc]'s low 7 bits */
    bool operand_is_relative(); /* code[pc]'s bit 7: the operand adds base */
    int operand32();            /* the little-endian word after the opcode */
    int operand16();            /* the signed halfword after the opcode */
    int operand8();             /* the signed byte after the opcode */
    void finish();              /* SCRIPT_VM_IDLE, then close() */
    /* Run one instruction: SCRIPT_RESULT_CONTINUE to go on, _WAIT after SCRIPT_OP_END (it calls
     * finish()), _UNHANDLED on an unknown opcode, _DIVIDE_BY_ZERO, else dispatch()'s result
     * (SCRIPT_OP_CALL). */
    ScriptResult execute();

    int state;     /* a ScriptVmState */
    u8 *code;      /* the CODE chunk's code (after its first word) */
    int pc;        /* the offset into code */
    u32 code_word; /* the CODE chunk's first word */
    u32 str_count; /* the STR chunk's string count */
    u8 *str_table; /* its offset table (str_count words) */
    u8 *str_data;  /* the strings, after the offset table; nothing reads it */
    /* how many tables the JUMP chunk has; nothing checks a switch's number against it */
    u32 jump_count;
    u8 *jump_table; /* its tables' offsets, then the tables (case count, default, entries) */
    ScriptStack stack;
    int vars[100]; /* the script's variables; parse clears them */
    int base;      /* a relative operand's base; only parse sets it (to 0) */
    u8 flag;       /* parse's flag argument */
    u32 steps;     /* execute() counts its instructions; parse zeroes it */
    u8 max_depth;  /* the deepest stack execute() saw; parse zeroes it */
    /* parse zeroes these two with the counters above; nothing else touches them */
    u32 unk_360;
    u32 unk_364;
};
IOH_CHECK_OFFSET(ScriptVm, unk_360, 0x360);

IOH_CHECK_OFFSET(ScriptVm, state, 0x004);
IOH_CHECK_OFFSET(ScriptVm, code, 0x008);
IOH_CHECK_OFFSET(ScriptVm, jump_table, 0x024);
IOH_CHECK_OFFSET(ScriptVm, stack, 0x028);
IOH_CHECK_OFFSET(ScriptVm, vars, 0x1c0);
IOH_CHECK_OFFSET(ScriptVm, base, 0x350);
IOH_CHECK_OFFSET(ScriptVm, steps, 0x358);
IOH_CHECK_OFFSET(ScriptVm, max_depth, 0x35c);
IOH_CHECK_OFFSET(ScriptVm, unk_364, 0x364);
IOH_CHECK_SIZE(ScriptVm, 0x368);

#endif
