// CodeWarrior ARM runtime library, object ll_div.o: long long division and remainder: _ll_mod, _ll_sdiv, _ll_udiv, _ull_mod (through _s32_div_f and _u32_div_not_0_f for 32-bit operands).
// mwcc calls these helpers for the soft-float and 64-bit / division operators. The runtime's helpers are hand-written
// ARM assembly (no C source exists), so this is a .s; it assembles with mwasmarm to retail's bytes. Object name and
// link order: pokediamond's arm9.lsf; the entry and label names as its RUNTIME_ll_div.s.
#include <asm/macros/function.inc>

	.extern _s32_div_f
	.extern _u32_div_not_0_f

	.text

	arm_func_start _ll_mod
_ll_mod:
	stmdb sp!, {r4, r5, r6, r7, fp, ip, lr}
	mov r4, r1
	orr r4, r4, #1
	b _02038764

	arm_func_start _ll_sdiv
_ll_sdiv:
	stmdb sp!, {r4, r5, r6, r7, fp, ip, lr}
	eor r4, r1, r3
	mov r4, r4, asr #1
	mov r4, r4, lsl #1
_02038764:
	orrs r5, r3, r2
	bne _02038774
	ldmia sp!, {r4, r5, r6, r7, fp, ip, lr}
	bx lr
_02038774:
	mov r5, r0, lsr #0x1f
	add r5, r5, r1
	mov r6, r2, lsr #0x1f
	add r6, r6, r3
	orrs r6, r5, r6
	bne _020387a8
	mov r1, r2
	bl _s32_div_f
	ands r4, r4, #1
	movne r0, r1
	mov r1, r0, asr #0x1f
	ldmia sp!, {r4, r5, r6, r7, fp, ip, lr}
	bx lr
_020387a8:
	cmp r1, #0
	bge _020387b8
	rsbs r0, r0, #0
	rsc r1, r1, #0
_020387b8:
	cmp r3, #0
	bge _020387c8
	rsbs r2, r2, #0
	rsc r3, r3, #0
_020387c8:
	orrs r5, r1, r0
	beq _020388ec
	mov r5, #0
	mov r6, #1
	cmp r3, #0
	bmi _020387f4
_020387e0:
	add r5, r5, #1
	adds r2, r2, r2
	adcs r3, r3, r3
	bpl _020387e0
	add r6, r6, r5
_020387f4:
	cmp r1, #0
	blt _02038814
_020387fc:
	cmp r6, #1
	beq _02038814
	sub r6, r6, #1
	adds r0, r0, r0
	adcs r1, r1, r1
	bpl _020387fc
_02038814:
	mov r7, #0
	mov ip, #0
	mov fp, #0
	b _0203883c
_02038824:
	orr ip, ip, #1
	subs r6, r6, #1
	beq _02038894
	adds r0, r0, r0
	adcs r1, r1, r1
	adcs r7, r7, r7
_0203883c:
	subs r0, r0, r2
	sbcs r1, r1, r3
	sbcs r7, r7, #0
	adds ip, ip, ip
	adc fp, fp, fp
	cmp r7, #0
	bge _02038824
_02038858:
	subs r6, r6, #1
	beq _0203888c
	adds r0, r0, r0
	adcs r1, r1, r1
	adc r7, r7, r7
	adds r0, r0, r2
	adcs r1, r1, r3
	adc r7, r7, #0
	adds ip, ip, ip
	adc fp, fp, fp
	cmp r7, #0
	bge _02038824
	b _02038858
_0203888c:
	adds r0, r0, r2
	adc r1, r1, r3
_02038894:
	ands r7, r4, #1
	moveq r0, ip
	moveq r1, fp
	beq _020388cc
	subs r7, r5, #0x20
	movge r0, r1, lsr r7
	bge _020388f0
	rsb r7, r5, #0x20
	mov r0, r0, lsr r5
	orr r0, r0, r1, lsl r7
	mov r1, r1, lsr r5
	b _020388cc
	mov r0, r1, lsr r7
	mov r1, #0
_020388cc:
	cmp r4, #0
	blt _020388dc
	ldmia sp!, {r4, r5, r6, r7, fp, ip, lr}
	bx lr
_020388dc:
	rsbs r0, r0, #0
	rsc r1, r1, #0
	ldmia sp!, {r4, r5, r6, r7, fp, ip, lr}
	bx lr
_020388ec:
	mov r0, #0
_020388f0:
	mov r1, #0
	cmp r4, #0
	blt _020388dc
	ldmia sp!, {r4, r5, r6, r7, fp, ip, lr}
	bx lr

	arm_func_start _ll_udiv
_ll_udiv:
	stmdb sp!, {r4, r5, r6, r7, fp, ip, lr}
	mov r4, #0
	b _02038918

	arm_func_start _ull_mod
_ull_mod:
	stmdb sp!, {r4, r5, r6, r7, fp, ip, lr}
	mov r4, #1
_02038918:
	orrs r5, r3, r2
	bne _02038928
	ldmia sp!, {r4, r5, r6, r7, fp, ip, lr}
	bx lr
_02038928:
	orrs r5, r1, r3
	bne _020387c8
	mov r1, r2
	bl _u32_div_not_0_f
	cmp r4, #0
	movne r0, r1
	mov r1, #0
	ldmia sp!, {r4, r5, r6, r7, fp, ip, lr}
	bx lr
