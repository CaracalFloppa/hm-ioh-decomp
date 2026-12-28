// CodeWarrior ARM runtime library, object f_sub.o: float subtraction: _frsb (b - a) and _fsub (operands of opposite sign go to f_add's __fadd_start).
// mwcc calls these helpers for the soft-float and 64-bit / division operators. The runtime's helpers are hand-written
// ARM assembly (no C source exists), so this is a .s; it assembles with mwasmarm to retail's bytes. Object name and
// link order: pokediamond's arm9.lsf; the entry and label names as its RUNTIME_f_sub.s.
// The C prototypes of the helpers game code calls by name:
// Prototype: float _fsub(float a, float b);
#include <asm/macros/function.inc>

	.extern __fadd_start

	.text

	arm_func_start _frsb
_frsb:
	eor r0, r0, r1
	eor r1, r0, r1
	eor r0, r0, r1

	arm_func_start _fsub
_fsub:
	eors r2, r0, r1
	eormi r1, r1, #0x80000000
	bmi __fadd_start
	.global __fsub_start
__fsub_start:
	subs ip, r0, r1
	eorcc ip, ip, #0x80000000
	subcc r0, r0, ip
	addcc r1, r1, ip
	mov r2, #0x80000000
	mov r3, r0, lsr #0x17
	orr r0, r2, r0, lsl #8
	ands ip, r3, #0xff
	cmpne ip, #0xff
	beq _020385f4
	mov ip, r1, lsr #0x17
	orr r1, r2, r1, lsl #8
	ands r2, ip, #0xff
	beq _02038634
_02038510:
	subs ip, r3, ip
	beq _02038558
	rsb r2, ip, #0x20
	movs r2, r1, lsl r2
	mov r1, r1, lsr ip
	orrne r1, r1, #1
	subs r0, r0, r1
	bpl _0203859c
	ands r1, r0, #0xff
	add r0, r0, r0
	mov r0, r0, lsr #9
	orr r0, r0, r3, lsl #23
	tst r1, #0x80
	bxeq lr
	ands r1, r1, #0x7f
	andeqs r1, r0, #1
	addne r0, r0, #1
	bx lr
_02038558:
	subs r0, r0, r1
	beq _02038700
	mov r2, r3, lsl #0x17
	and r2, r2, #0x80000000
	bic r3, r3, #0x100
	clz ip, r0
	movs r0, r0, lsl ip
	sub r3, r3, ip
	cmp r3, #0
	bgt _0203858c
	rsb r3, r3, #9
	orr r0, r2, r0, lsr r3
	bx lr
_0203858c:
	add r0, r0, r0
	orr r0, r2, r0, lsr #9
	orr r0, r0, r3, lsl #23
	bx lr
_0203859c:
	mov r2, r3, lsl #0x17
	and r2, r2, #0x80000000
	bic r3, r3, #0x100
	clz ip, r0
	movs r0, r0, lsl ip
	sub r3, r3, ip
	cmp r3, #0
	bgt _020385c8
	rsb r3, r3, #9
	orr r0, r2, r0, lsr r3
	bx lr
_020385c8:
	ands r1, r0, #0xff
	add r0, r0, r0
	orr r0, r2, r0, lsr #9
	orr r0, r0, r3, lsl #23
	bxeq lr
	tst r1, #0x80
	bxeq lr
	ands r1, r1, #0x7f
	andeqs r1, r0, #1
	addne r0, r0, #1
	bx lr
_020385f4:
	cmp r3, #0x100
	movge r2, #0x80000000
	movlt r2, #0
	ands r3, r3, #0xff
	beq _0203865c
	movs r0, r0, lsl #1
	bne _02038734
	mov ip, r1, lsr #0x17
	mov r1, r1, lsl #9
	ands ip, ip, #0xff
	beq _02038728
	cmp ip, #0xff
	blt _02038728
	cmp r1, #0
	beq _0203873c
	b _02038734
_02038634:
	cmp ip, #0x100
	movge r2, #0x80000000
	movlt r2, #0
	and r3, r3, #0xff
	ands ip, ip, #0xff
	beq _020386c4
_0203864c:
	eor r2, r2, #0x80000000
	movs r1, r1, lsl #1
	bne _02038734
	b _02038728
_0203865c:
	movs r0, r0, lsl #1
	beq _02038694
	mov r0, r0, lsr #1
	mov r3, #1
	mov ip, r1, lsr #0x17
	mov r1, r1, lsl #8
	ands ip, ip, #0xff
	beq _020386c4
	cmp ip, #0xff
	beq _0203864c
	orr r1, r1, #0x80000000
	orr r3, r3, r2, lsr #23
	orr ip, ip, r2, lsr #23
	b _02038510
_02038694:
	mov r3, r1, lsr #0x17
	mov r0, r1, lsl #9
	ands r2, r3, #0xff
	beq _020386b8
	cmp r2, #0xff
	blt _020386e0
	cmp r0, #0
	bne _02038720
	b _02038728
_020386b8:
	cmp r0, #0
	beq _02038700
	b _020386e0
_020386c4:
	movs r1, r1, lsl #1
	beq _020386e8
	mov r1, r1, lsr #1
	mov ip, #1
	orr ip, ip, r2, lsr #23
	orr r3, r3, r2, lsr #23
	b _02038510
_020386e0:
	mov r0, r1
	bx lr
_020386e8:
	cmp r0, #0
	subges r3, r3, #1
	add r0, r0, r0
	orr r0, r2, r0, lsr #9
	orr r0, r0, r3, lsl #23
	bx lr
_02038700:
	mov r0, #0
	bx lr
	cmp r0, #0
	subges r3, r3, #1
	add r0, r0, r0
	mov r0, r0, lsr #9
	orr r0, r0, r3, lsl #23
	bx lr
_02038720:
	mvn r0, #0x80000000
	bx lr
_02038728:
	mov r0, #0xff000000
	orr r0, r2, r0, lsr #1
	bx lr
_02038734:
	mvn r0, #0x80000000
	bx lr
_0203873c:
	mvn r0, #0x80000000
	bx lr
