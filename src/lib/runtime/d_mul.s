// CodeWarrior ARM runtime library, object d_mul.o: double multiplication: _dmul.
// mwcc calls these helpers for the soft-float and 64-bit / division operators. The runtime's helpers are hand-written
// ARM assembly (no C source exists), so this is a .s; it assembles with mwasmarm to retail's bytes. Object name and
// link order: pokediamond's arm9.lsf; the entry and label names as its RUNTIME_d_mul.s.
#include <asm/macros/function.inc>


	.text

	arm_func_start _dmul
_dmul:
	stmdb sp!, {r4, r5, r6, r7, lr}
	eor lr, r1, r3
	and lr, lr, #0x80000000
	mov ip, r1, lsr #0x14
	mov r1, r1, lsl #0xb
	orr r1, r1, r0, lsr #21
	mov r0, r0, lsl #0xb
	movs r6, ip, lsl #0x15
	cmnne r6, #0x200000
	beq _02036ecc
	orr r1, r1, #0x80000000
	bic ip, ip, #0x800
	mov r4, r3, lsr #0x14
	mov r3, r3, lsl #0xb
	orr r3, r3, r2, lsr #21
	mov r2, r2, lsl #0xb
	movs r5, r4, lsl #0x15
	cmnne r5, #0x200000
	beq _02036f14
	orr r3, r3, #0x80000000
	bic r4, r4, #0x800
_02036e18:
	add ip, r4, ip
	umull r5, r4, r0, r2
	umull r7, r6, r0, r3
	adds r4, r7, r4
	adc r6, r6, #0
	umull r7, r0, r1, r2
	adds r4, r7, r4
	adcs r0, r0, r6
	umull r7, r2, r1, r3
	adc r1, r2, #0
	adds r0, r0, r7
	adc r1, r1, #0
	orrs r4, r4, r5
	orrne r0, r0, #1
	cmp r1, #0
	blt _02036e64
	sub ip, ip, #1
	adds r0, r0, r0
	adc r1, r1, r1
_02036e64:
	add ip, ip, #2
	subs ip, ip, #0x400
	bmi _02037000
	beq _02037000
	mov r6, ip, lsl #0x14
	cmn r6, #0x100000
	bmi _02037100
	movs r2, r0, lsl #0x15
	mov r0, r0, lsr #0xb
	orr r0, r0, r1, lsl #21
	add r1, r1, r1
	orr r1, lr, r1, lsr #12
	orr r1, r1, ip, lsl #20
	ldmeqia sp!, {r4, r5, r6, r7, lr}
	bxeq lr
	tst r2, #0x80000000
	ldmeqia sp!, {r4, r5, r6, r7, lr}
	bxeq lr
	movs r2, r2, lsl #1
	andeqs r2, r0, #1
	ldmeqia sp!, {r4, r5, r6, r7, lr}
	bxeq lr
	adds r0, r0, #1
	adc r1, r1, #0
	ldmia sp!, {r4, r5, r6, r7, lr}
	bx lr
_02036ecc:
	bics ip, ip, #0x800
	beq _02036f28
	orrs r6, r0, r1, lsl #1
	bne _020370b4
	mov r4, r3, lsr #0x14
	mov r3, r3, lsl #0xb
	orr r3, r3, r2, lsr #21
	mov r2, r2, lsl #0xb
	movs r5, r4, lsl #0x15
	beq _02036f08
	cmn r5, #0x200000
	bne _020370a0
	orrs r5, r2, r3, lsl #1
	beq _020370a0
	b _020370b4
_02036f08:
	orrs r5, r3, r2
	beq _020370c8
	b _020370a0
_02036f14:
	bics r4, r4, #0x800
	beq _02036fbc
	orrs r6, r2, r3, lsl #1
	bne _020370b4
	b _020370a0
_02036f28:
	orrs r6, r0, r1, lsl #1
	beq _02036f90
	mov ip, #1
	cmp r1, #0
	bne _02036f4c
	sub ip, ip, #0x20
	movs r1, r0
	mov r0, #0
	bmi _02036f68
_02036f4c:
	clz r6, r1
	movs r1, r1, lsl r6
	rsb r6, r6, #0x20
	orr r1, r1, r0, lsr r6
	rsb r6, r6, #0x20
	mov r0, r0, lsl r6
	sub ip, ip, r6
_02036f68:
	mov r4, r3, lsr #0x14
	mov r3, r3, lsl #0xb
	orr r3, r3, r2, lsr #21
	mov r2, r2, lsl #0xb
	movs r5, r4, lsl #0x15
	cmnne r5, #0x200000
	beq _02036f14
	orr r3, r3, #0x80000000
	bic r4, r4, #0x800
	b _02036e18
_02036f90:
	mov r4, r3, lsr #0x14
	mov r3, r3, lsl #0xb
	orr r3, r3, r2, lsr #21
	mov r2, r2, lsl #0xb
	movs r5, r4, lsl #0x15
	beq _02037114
	cmn r5, #0x200000
	bne _02037114
	orrs r6, r2, r3, lsl #1
	beq _020370c8
	b _020370b4
_02036fbc:
	orrs r5, r2, r3, lsl #1
	beq _02037114
	mov r4, #1
	cmp r3, #0
	bne _02036fe0
	sub r4, r4, #0x20
	movs r3, r2
	mov r2, #0
	bmi _02036e18
_02036fe0:
	clz r6, r3
	movs r3, r3, lsl r6
	rsb r6, r6, #0x20
	orr r3, r3, r2, lsr r6
	rsb r6, r6, #0x20
	mov r2, r2, lsl r6
	sub r4, r4, r6
	b _02036e18
_02037000:
	cmn ip, #0x34
	beq _02037098
	bmi _020370f0
	mov r2, r1
	mov r3, r0
	add r4, ip, #0x34
	cmp r4, #0x20
	movge r2, r3
	movge r3, #0
	subge r4, r4, #0x20
	rsb r5, r4, #0x20
	mov r2, r2, lsl r4
	orr r2, r2, r3, lsr r5
	movs r3, r3, lsl r4
	orrne r2, r2, #1
	rsb ip, ip, #0xc
	cmp ip, #0x20
	movge r0, r1
	movge r1, #0
	subge ip, ip, #0x20
	rsb r4, ip, #0x20
	mov r0, r0, lsr ip
	orr r0, r0, r1, lsl r4
	orr r1, lr, r1, lsr ip
	cmp r2, #0
	ldmeqia sp!, {r4, r5, r6, r7, lr}
	bxeq lr
	tst r2, #0x80000000
	ldmeqia sp!, {r4, r5, r6, r7, lr}
	bxeq lr
	movs r2, r2, lsl #1
	andeqs r2, r0, #1
	ldmeqia sp!, {r4, r5, r6, r7, lr}
	bxeq lr
	adds r0, r0, #1
	adc r1, r1, #0
	ldmia sp!, {r4, r5, r6, r7, lr}
	bx lr
_02037098:
	orr r0, r0, r1, lsl #1
	b _020370d8
_020370a0:
	ldr r1, _02037124
	orr r1, lr, r1
	mov r0, #0
	ldmia sp!, {r4, r5, r6, r7, lr}
	bx lr
_020370b4:
	mov r1, r3
	mvn r0, #0
	bic r1, r0, #0x80000000
	ldmia sp!, {r4, r5, r6, r7, lr}
	bx lr
_020370c8:
	mvn r0, #0
	bic r1, r0, #0x80000000
	ldmia sp!, {r4, r5, r6, r7, lr}
	bx lr
_020370d8:
	movs r2, r0
	mov r1, lr
	mov r0, #0
	addne r0, r0, #1
	ldmia sp!, {r4, r5, r6, r7, lr}
	bx lr
_020370f0:
	mov r1, lr
	mov r0, #0
	ldmia sp!, {r4, r5, r6, r7, lr}
	bx lr
_02037100:
	ldr r1, _02037124
	orr r1, lr, r1
	mov r0, #0
	ldmia sp!, {r4, r5, r6, r7, lr}
	bx lr
_02037114:
	mov r1, lr
	mov r0, #0
	ldmia sp!, {r4, r5, r6, r7, lr}
	bx lr
_02037124:
	.word 0x7FF00000
