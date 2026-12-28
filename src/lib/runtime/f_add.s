// CodeWarrior ARM runtime library, object f_add.o: float addition: _fadd (operands of opposite sign go to f_sub's __fsub_start).
// mwcc calls these helpers for the soft-float and 64-bit / division operators. The runtime's helpers are hand-written
// ARM assembly (no C source exists), so this is a .s; it assembles with mwasmarm to retail's bytes. Object name and
// link order: pokediamond's arm9.lsf; the entry and label names as its RUNTIME_f_add.s.
// The C prototypes of the helpers game code calls by name:
// Prototype: float _fadd(float a, float b);
#include <asm/macros/function.inc>

	.extern __fsub_start

	.text

	arm_func_start _fadd
_fadd:
	eors r2, r0, r1
	eormi r1, r1, #0x80000000
	bmi __fsub_start
	.global __fadd_start
__fadd_start:
	subs ip, r0, r1
	subcc r0, r0, ip
	addcc r1, r1, ip
	mov r2, #0x80000000
	mov r3, r0, lsr #0x17
	orr r0, r2, r0, lsl #8
	ands ip, r3, #0xff
	cmpne ip, #0xff
	beq _02037730
	mov ip, r1, lsr #0x17
	orr r1, r2, r1, lsl #8
	ands r2, ip, #0xff
	beq _02037770
_020376d0:
	subs ip, r3, ip
	beq _020376e8
	rsb r2, ip, #0x20
	movs r2, r1, lsl r2
	mov r1, r1, lsr ip
	orrne r1, r1, #1
_020376e8:
	adds r0, r0, r1
	bcc _02037708
	and r1, r0, #1
	orr r0, r1, r0, rrx
	add r3, r3, #1
	and r2, r3, #0xff
	cmp r2, #0xff
	beq _02037878
_02037708:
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
_02037730:
	cmp r3, #0x100
	movge r2, #0x80000000
	movlt r2, #0
	ands r3, r3, #0xff
	beq _02037794
	movs r0, r0, lsl #1
	bne _020378a4
	mov ip, r1, lsr #0x17
	mov r1, r1, lsl #9
	ands ip, ip, #0xff
	beq _02037898
	cmp ip, #0xff
	blt _02037898
	cmp r1, #0
	beq _02037898
	b _020378a4
_02037770:
	cmp r3, #0x100
	movge r2, #0x80000000
	movlt r2, #0
	and r3, r3, #0xff
	ands ip, ip, #0xff
	beq _020377f0
_02037788:
	movs r1, r1, lsl #1
	bne _020378a4
	b _02037898
_02037794:
	movs r0, r0, lsl #1
	beq _020377cc
	mov r3, #1
	mov r0, r0, lsr #1
	mov ip, r1, lsr #0x17
	mov r1, r1, lsl #8
	ands ip, ip, #0xff
	beq _020377f0
	cmp ip, #0xff
	beq _02037788
	orr r1, r1, #0x80000000
	orr r3, r3, r2, lsr #23
	orr ip, ip, r2, lsr #23
	b _020376d0
_020377cc:
	mov r3, r1, lsr #0x17
	mov r0, r1, lsl #9
	ands r3, r3, #0xff
	beq _02037858
	cmp r3, #0xff
	blt _02037858
	cmp r0, #0
	beq _02037898
	b _02037890
_020377f0:
	movs r1, r1, lsl #1
	beq _02037860
	mov r1, r1, lsr #1
	mov ip, #1
	orr r3, r3, r2, lsr #23
	orr ip, ip, r2, lsr #23
	cmp r0, #0
	bmi _020376d0
	adds r0, r0, r1
	bcc _02037824
	and r1, r0, #1
	orr r0, r1, r0, rrx
	add ip, ip, #1
_02037824:
	cmp r0, #0
	subge ip, ip, #1
	ands r1, r0, #0xff
	add r0, r0, r0
	mov r0, r0, lsr #9
	orr r0, r0, ip, lsl #23
	bxeq lr
	tst r1, #0x80
	bxeq lr
	ands r1, r1, #0x7f
	andeqs r1, r0, #1
	addne r0, r0, #1
	bx lr
_02037858:
	mov r0, r1
	bx lr
_02037860:
	cmp r0, #0
	subges r3, r3, #1
	add r0, r0, r0
	orr r0, r2, r0, lsr #9
	orr r0, r0, r3, lsl #23
	bx lr
_02037878:
	cmp r3, #0x100
	movge r2, #0x80000000
	movlt r2, #0
	mov r0, #0xff000000
	orr r0, r2, r0, lsr #1
	bx lr
_02037890:
	mvn r0, #0x80000000
	bx lr
_02037898:
	mov r0, #0xff000000
	orr r0, r2, r0, lsr #1
	bx lr
_020378a4:
	mvn r0, #0x80000000
	bx lr
