// CodeWarrior ARM runtime library, object f_mul.o: float multiplication: _fmul.
// mwcc calls these helpers for the soft-float and 64-bit / division operators. The runtime's helpers are hand-written
// ARM assembly (no C source exists), so this is a .s; it assembles with mwasmarm to retail's bytes. Object name and
// link order: pokediamond's arm9.lsf; the entry and label names as its RUNTIME_f_mul.s.
// The C prototypes of the helpers game code calls by name:
// Prototype: float _fmul(float a, float b);
#include <asm/macros/function.inc>


	.text

	arm_func_start _fmul
_fmul:
	eor r2, r0, r1
	and r2, r2, #0x80000000
	mov ip, #0xff
	ands r3, ip, r0, lsr #23
	mov r0, r0, lsl #8
	cmpne r3, #0xff
	beq _0203835c
	orr r0, r0, #0x80000000
	ands ip, ip, r1, lsr #23
	mov r1, r1, lsl #8
	cmpne ip, #0xff
	beq _0203839c
	orr r1, r1, #0x80000000
_02038314:
	add ip, r3, ip
	umull r1, r3, r0, r1
	movs r0, r3
	addpl r0, r0, r0
	subpl ip, ip, #1
	subs ip, ip, #0x7f
	bmi _02038428
	cmp ip, #0xfe
	bge _02038494
	ands r3, r0, #0xff
	orr r0, r2, r0, lsr #8
	add r0, r0, ip, lsl #23
	tst r3, #0x80
	bxeq lr
	orrs r1, r1, r3, lsl #25
	andeqs r3, r0, #1
	addne r0, r0, #1
	bx lr
_0203835c:
	cmp r3, #0
	beq _020383b0
	movs r0, r0, lsl #1
	bne _02038484
	mov ip, r1, lsr #0x17
	mov r1, r1, lsl #9
	ands ip, ip, #0xff
	beq _02038390
	cmp ip, #0xff
	blt _02038478
	cmp r1, #0
	beq _02038478
	b _02038484
_02038390:
	cmp r1, #0
	beq _0203848c
	b _02038478
_0203839c:
	cmp ip, #0
	beq _0203840c
_020383a4:
	movs r1, r1, lsl #1
	bne _02038484
	b _02038478
_020383b0:
	movs r0, r0, lsl #1
	beq _020383e8
	mov r0, r0, lsr #1
	clz r3, r0
	movs r0, r0, lsl r3
	rsb r3, r3, #1
	mov ip, r1, lsr #0x17
	mov r1, r1, lsl #8
	ands ip, ip, #0xff
	beq _0203840c
	cmp ip, #0xff
	beq _020383a4
	orr r1, r1, #0x80000000
	b _02038314
_020383e8:
	mov ip, r1, lsr #0x17
	mov r1, r1, lsl #9
	ands ip, ip, #0xff
	beq _020384b8
	cmp ip, #0xff
	blt _020384b8
	cmp r1, #0
	beq _0203848c
	b _02038484
_0203840c:
	movs r1, r1, lsl #1
	beq _020384b8
	mov r1, r1, lsr #1
	clz ip, r1
	movs r1, r1, lsl ip
	rsb ip, ip, #1
	b _02038314
_02038428:
	cmn ip, #0x18
	beq _02038470
	bmi _020384b0
	cmp r1, #0
	orrne r0, r0, #1
	mov r3, r0
	mov r0, r0, lsr #8
	rsb ip, ip, #0
	orr r0, r2, r0, lsr ip
	rsb ip, ip, #0x18
	movs r1, r3, lsl ip
	bxeq lr
	tst r1, #0x80000000
	bxeq lr
	movs r1, r1, lsl #1
	andeqs r1, r0, #1
	addne r0, r0, #1
	bx lr
_02038470:
	mov r0, r0, lsl #1
	b _020384a0
_02038478:
	mov r0, #0xff000000
	orr r0, r2, r0, lsr #1
	bx lr
_02038484:
	mvn r0, #0x80000000
	bx lr
_0203848c:
	mvn r0, #0x80000000
	bx lr
_02038494:
	mov r0, #0xff000000
	orr r0, r2, r0, lsr #1
	bx lr
_020384a0:
	movs r1, r0
	mov r0, r2
	addne r0, r0, #1
	bx lr
_020384b0:
	mov r0, r2
	bx lr
_020384b8:
	mov r0, r2
	bx lr
