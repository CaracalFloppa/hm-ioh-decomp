// CodeWarrior ARM runtime library, object d_add.o: double addition: _dadd (a + b; operands of opposite sign go to d_sub's __dsub_start).
// mwcc calls these helpers for the soft-float and 64-bit / division operators. The runtime's helpers are hand-written
// ARM assembly (no C source exists), so this is a .s; it assembles with mwasmarm to retail's bytes. Object name and
// link order: pokediamond's arm9.lsf; the entry and label names as its RUNTIME_d_add.s.
#include <asm/macros/function.inc>

	.extern __dsub_start

	.text

	arm_func_start _dadd
_dadd:
	stmdb sp!, {r4, lr}
	eors ip, r1, r3
	eormi r3, r3, #0x80000000
	bmi __dsub_start
	.global __dadd_start
__dadd_start:
	subs ip, r0, r2
	sbcs lr, r1, r3
	bcs _02036874
	adds r2, r2, ip
	adc r3, r3, lr
	subs r0, r0, ip
	sbc r1, r1, lr
_02036874:
	mov lr, #0x80000000
	mov ip, r1, lsr #0x14
	orr r1, lr, r1, lsl #11
	orr r1, r1, r0, lsr #21
	mov r0, r0, lsl #0xb
	movs r4, ip, lsl #0x15
	cmnne r4, #0x200000
	beq _02036970
	mov r4, r3, lsr #0x14
	orr r3, lr, r3, lsl #11
	orr r3, r3, r2, lsr #21
	mov r2, r2, lsl #0xb
	movs lr, r4, lsl #0x15
	beq _020369b8
_020368ac:
	subs r4, ip, r4
	beq _02036904
	cmp r4, #0x20
	ble _020368e8
	cmp r4, #0x38
	movge r4, #0x3f
	sub r4, r4, #0x20
	rsb lr, r4, #0x20
	orrs lr, r2, r3, lsl lr
	mov r2, r3, lsr r4
	orrne r2, r2, #1
	adds r0, r0, r2
	adcs r1, r1, #0
	bcc _0203692c
	b _02036910
_020368e8:
	rsb lr, r4, #0x20
	movs lr, r2, lsl lr
	rsb lr, r4, #0x20
	mov r2, r2, lsr r4
	orr r2, r2, r3, lsl lr
	mov r3, r3, lsr r4
	orrne r2, r2, #1
_02036904:
	adds r0, r0, r2
	adcs r1, r1, r3
	bcc _0203692c
_02036910:
	add ip, ip, #1
	and r4, r0, #1
	movs r1, r1, rrx
	orr r0, r4, r0, rrx
	mov lr, ip, lsl #0x15
	cmn lr, #0x200000
	beq _02036b3c
_0203692c:
	movs r2, r0, lsl #0x15
	mov r0, r0, lsr #0xb
	orr r0, r0, r1, lsl #21
	add r1, r1, r1
	mov r1, r1, lsr #0xc
	orr r1, r1, ip, lsl #20
	tst r2, #0x80000000
	ldmeqia sp!, {r4, lr}
	bxeq lr
	movs r2, r2, lsl #1
	andeqs r2, r0, #1
	ldmeqia sp!, {r4, lr}
	bxeq lr
	adds r0, r0, #1
	adc r1, r1, #0
	ldmia sp!, {r4, lr}
	bx lr
_02036970:
	cmp ip, #0x800
	movge lr, #0x80000000
	movlt lr, #0
	bics ip, ip, #0x800
	beq _020369dc
	orrs r4, r0, r1, lsl #1
	bne _02036b18
	mov r4, r3, lsr #0x14
	mov r3, r3, lsl #0xb
	orr r3, r3, r2, lsr #21
	mov r2, r2, lsl #0xb
	movs r4, r4, lsl #0x15
	beq _02036b04
	cmn r4, #0x200000
	bne _02036b04
	orrs r4, r2, r3, lsl #1
	beq _02036b04
	b _02036b18
_020369b8:
	cmp r4, #0x800
	movge lr, #0x80000000
	movlt lr, #0
	bic ip, ip, #0x800
	bics r4, r4, #0x800
	beq _02036a48
	orrs r4, r2, r3, lsl #1
	bne _02036b18
	b _02036b04
_020369dc:
	orrs r4, r0, r1, lsl #1
	beq _02036a1c
	mov ip, #1
	bic r1, r1, #0x80000000
	mov r4, r3, lsr #0x14
	mov r3, r3, lsl #0xb
	orr r3, r3, r2, lsr #21
	mov r2, r2, lsl #0xb
	movs r4, r4, lsl #0x15
	cmnne r4, #0x200000
	mov r4, r4, lsr #0x15
	orr r4, r4, lr, lsr #20
	beq _020369b8
	orr r3, r3, #0x80000000
	orr ip, ip, lr, lsr #20
	b _020368ac
_02036a1c:
	mov ip, r3, lsr #0x14
	mov r1, r3, lsl #0xb
	orr r1, r1, r2, lsr #21
	mov r0, r2, lsl #0xb
	movs r4, ip, lsl #0x15
	beq _02036ad0
	cmn r4, #0x200000
	bne _02036ad0
	orrs r4, r0, r1, lsl #1
	beq _02036b04
	b _02036b1c
_02036a48:
	orrs r4, r2, r3, lsl #1
	beq _02036ae0
	mov r4, #1
	bic r3, r3, #0x80000000
	cmp r1, #0
	bpl _02036a6c
	orr ip, ip, lr, lsr #20
	orr r4, r4, lr, lsr #20
	b _020368ac
_02036a6c:
	adds r0, r0, r2
	adcs r1, r1, r3
	bcc _02036a8c
	add ip, ip, #1
	and r4, r0, #1
	movs r1, r1, rrx
	mov r0, r0, rrx
	orr r0, r0, r4
_02036a8c:
	cmp r1, #0
	subges ip, ip, #1
	movs r2, r0, lsl #0x15
	mov r0, r0, lsr #0xb
	orr r0, r0, r1, lsl #21
	add r1, r1, r1
	orr r1, lr, r1, lsr #12
	orr r1, r1, ip, lsl #20
	ldmeqia sp!, {r4, lr}
	bxeq lr
	tst r2, #0x80000000
	ldmeqia sp!, {r4, lr}
	bxeq lr
	movs r2, r2, lsl #1
	andeqs r2, r0, #1
	ldmeqia sp!, {r4, lr}
	bxeq lr
_02036ad0:
	mov r1, r3
	mov r0, r2
	ldmia sp!, {r4, lr}
	bx lr
_02036ae0:
	cmp r1, #0
	subges ip, ip, #1
	mov r0, r0, lsr #0xb
	orr r0, r0, r1, lsl #21
	add r1, r1, r1
	orr r1, lr, r1, lsr #12
	orr r1, r1, ip, lsl #20
	ldmia sp!, {r4, lr}
	bx lr
_02036b04:
	ldr r1, _02036b5c
	orr r1, lr, r1
	mov r0, #0
	ldmia sp!, {r4, lr}
	bx lr
_02036b18:
	mov r1, r3
_02036b1c:
	mvn r0, #0
	bic r1, r0, #0x80000000
	ldmia sp!, {r4, lr}
	bx lr
	mvn r0, #0
	bic r1, r0, #0x80000000
	ldmia sp!, {r4, lr}
	bx lr
_02036b3c:
	cmp ip, #0x800
	movge lr, #0x80000000
	movlt lr, #0
	ldr r1, _02036b5c
	orr r1, lr, r1
	mov r0, #0
	ldmia sp!, {r4, lr}
	bx lr
_02036b5c:
	.word 0x7FF00000
