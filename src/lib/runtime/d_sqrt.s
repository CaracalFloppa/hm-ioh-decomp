// CodeWarrior ARM runtime library, object d_sqrt.o: double square root: _dsqrt (sqrt of a negative or a NaN sets errno to EDOM).
// mwcc calls these helpers for the soft-float and 64-bit / division operators. The runtime's helpers are hand-written
// ARM assembly (no C source exists), so this is a .s; it assembles with mwasmarm to retail's bytes. Object name and
// link order: pokediamond's arm9.lsf; the entry and label names as its RUNTIME_d_sqrt.s.
#include <asm/macros/function.inc>

	.extern errno

	.text

	arm_func_start _dsqrt
_dsqrt:
	stmdb sp!, {r4, r5, r6, lr}
	ldr r2, _020372b8
	cmp r1, r2
	bcs _02037274
	movs ip, r1, lsr #0x14
	beq _02037220
	bic r1, r1, r2
	orr r1, r1, #0x100000
_02037148:
	movs ip, ip, asr #1
	bcs _0203715c
	sub ip, ip, #1
	movs r0, r0, lsl #1
	adc r1, r1, r1
_0203715c:
	movs r3, r0, lsl #1
	adc r1, r1, r1
	mov r2, #0
	mov r4, #0
	mov lr, #0x200000
_02037170:
	add r6, r4, lr
	cmp r6, r1
	addle r4, r6, lr
	suble r1, r1, r6
	addle r2, r2, lr
	movs r3, r3, lsl #1
	adc r1, r1, r1
	movs lr, lr, lsr #1
	bne _02037170
	mov r0, #0
	mov r5, #0
	cmp r1, r4
	cmpeq r3, #0x80000000
	bcc _020371b8
	subs r3, r3, #0x80000000
	sbc r1, r1, r4
	add r4, r4, #1
	mov r0, #0x80000000
_020371b8:
	movs r3, r3, lsl #1
	adc r1, r1, r1
	mov lr, #0x40000000
_020371c4:
	add r6, r5, lr
	cmp r4, r1
	cmpeq r6, r3
	bhi _020371e4
	add r5, r6, lr
	subs r3, r3, r6
	sbc r1, r1, r4
	add r0, r0, lr
_020371e4:
	movs r3, r3, lsl #1
	adc r1, r1, r1
	movs lr, lr, lsr #1
	bne _020371c4
	orrs r1, r1, r3
	biceq r0, r0, #1
	movs r1, r2, lsr #1
	movs r0, r0, rrx
	adcs r0, r0, #0
	adc r1, r1, #0
	add r1, r1, #0x20000000
	sub r1, r1, #0x100000
	add r1, r1, ip, lsl #20
	ldmia sp!, {r4, r5, r6, lr}
	bx lr
_02037220:
	cmp r1, #0
	bne _02037250
	cmp r0, #0
	ldmeqia sp!, {r4, r5, r6, lr}
	bxeq lr
	mvn ip, #0x13
	clz r5, r0
	movs r0, r0, lsl r5
	sub ip, ip, r5
	mov r1, r0, lsr #0xb
	mov r0, r0, lsl #0x15
	b _02037148
_02037250:
	clz r2, r1
	movs r1, r1, lsl r2
	rsb r2, r2, #0x2b
	mov r1, r1, lsr #0xb
	orr r1, r1, r0, lsr r2
	rsb r2, r2, #0x20
	mov r0, r0, lsl r2
	rsb ip, r2, #1
	b _02037148
_02037274:
	tst r1, #0x80000000
	beq _02037290
	bics r3, r1, #0x80000000
	cmpeq r0, #0
	ldmeqia sp!, {r4, r5, r6, lr}
	bxeq lr
	b _0203729c
_02037290:
	orrs r2, r0, r1, lsl #12
	ldmeqia sp!, {r4, r5, r6, lr}
	bxeq lr
_0203729c:
	ldr r2, _020372bc
	orr r1, r1, r2
	ldr r3, _020372c0
	mov r4, #0x21
	str r4, [r3]
	ldmia sp!, {r4, r5, r6, lr}
	bx lr
_020372b8:
	.word 0x7FF00000
_020372bc:
	.word 0x7FF80000
_020372c0:
	.word errno
