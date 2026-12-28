// CodeWarrior ARM runtime library, object f_cmp.o: double and float comparisons: _dgr, _dleq, _dls, _deq, _dneq, _fgr, _fleq, _fls, _feq (the result in r0 and the flags).
// mwcc calls these helpers for the soft-float and 64-bit / division operators. The runtime's helpers are hand-written
// ARM assembly (no C source exists), so this is a .s; it assembles with mwasmarm to retail's bytes. Object name and
// link order: pokediamond's arm9.lsf; the entry and label names as its RUNTIME_f_cmp.s.
// The C prototypes of the helpers game code calls by name:
// Prototype: int _fgr(float a, float b);
#include <asm/macros/function.inc>


	.text

	arm_func_start _dgr
_dgr:
	mov ip, #0x200000
	cmn ip, r1, lsl #1
	bcs _02037928
	cmn ip, r3, lsl #1
	bcs _0203793c
_020378c8:
	orrs ip, r3, r1
	bmi _020378f8
	cmp r1, r3
	cmpeq r0, r2
	movhi r0, #1
	movls r0, #0
	bx lr
_020378e4:
	mov r0, #0
	mrs ip, cpsr
	bic ip, ip, #0x20000000
	msr cpsr_f, ip
	bx lr
_020378f8:
	orr ip, r0, ip, lsl #1
	orrs ip, ip, r2
	moveq r0, #0
	mrs ip, cpsr
	bic ip, ip, #0x20000000
	msr cpsr_f, ip
	bxeq lr
	cmp r3, r1
	cmpeq r2, r0
	movhi r0, #1
	movls r0, #0
	bx lr
_02037928:
	bne _020378e4
	cmp r0, #0
	bhi _020378e4
	cmn ip, r3, lsl #1
	bcc _020378c8
_0203793c:
	bne _020378e4
	cmp r2, #0
	bhi _020378e4
	b _020378c8

	arm_func_start _dleq
_dleq:
	mov ip, #0x200000
	cmn ip, r1, lsl #1
	bcs _020379cc
	cmn ip, r3, lsl #1
	bcs _020379e0
_02037960:
	orrs ip, r3, r1
	bmi _02037994
	cmp r1, r3
	cmpeq r0, r2
	movls r0, #1
	movhi r0, #0
	bx lr
_0203797c:
	mov r0, #0
	mrs ip, cpsr
	bic ip, ip, #0x40000000
	orr ip, ip, #0x20000000
	msr cpsr_f, ip
	bx lr
_02037994:
	orr ip, r0, ip, lsl #1
	orrs ip, ip, r2
	moveq r0, #1
	bne _020379b8
	mrs ip, cpsr
	bic ip, ip, #0x20000000
	orr ip, ip, #0x40000000
	msr cpsr_f, ip
	bxeq lr
_020379b8:
	cmp r3, r1
	cmpeq r2, r0
	movls r0, #1
	movhi r0, #0
	bx lr
_020379cc:
	bne _0203797c
	cmp r0, #0
	bhi _0203797c
	cmn ip, r3, lsl #1
	bcc _02037960
_020379e0:
	bne _0203797c
	cmp r2, #0
	bhi _0203797c
	b _02037960

	arm_func_start _dls
_dls:
	mov ip, #0x200000
	cmn ip, r1, lsl #1
	bcs _02037a68
	cmn ip, r3, lsl #1
	bcs _02037a7c
_02037a04:
	orrs ip, r3, r1
	bmi _02037a34
	cmp r1, r3
	cmpeq r0, r2
	movcc r0, #1
	movcs r0, #0
	bx lr
_02037a20:
	mov r0, #0
	mrs ip, cpsr
	orr ip, ip, #0x20000000
	msr cpsr_f, ip
	bx lr
_02037a34:
	orr ip, r0, ip, lsl #1
	orrs ip, ip, r2
	moveq r0, #0
	bne _02037a54
	mrs ip, cpsr
	orr ip, ip, #0x20000000
	msr cpsr_f, ip
	bxeq lr
_02037a54:
	cmp r3, r1
	cmpeq r2, r0
	movcc r0, #1
	movcs r0, #0
	bx lr
_02037a68:
	bne _02037a20
	cmp r0, #0
	bhi _02037a20
	cmn ip, r3, lsl #1
	bcc _02037a04
_02037a7c:
	bne _02037a20
	cmp r2, #0
	bhi _02037a20
	b _02037a04

	arm_func_start _deq
_deq:
	mov ip, #0x200000
	cmn ip, r1, lsl #1
	bcs _02037af4
	cmn ip, r3, lsl #1
	bcs _02037b08
_02037aa0:
	orrs ip, r3, r1
	bmi _02037ad0
	cmp r1, r3
	cmpeq r0, r2
	moveq r0, #1
	movne r0, #0
	bx lr
_02037abc:
	mov r0, #0
	mrs ip, cpsr
	bic ip, ip, #0x40000000
	msr cpsr_f, ip
	bx lr
_02037ad0:
	orr ip, r0, ip, lsl #1
	orrs ip, ip, r2
	moveq r0, #1
	bxeq lr
	cmp r3, r1
	cmpeq r2, r0
	moveq r0, #1
	movne r0, #0
	bx lr
_02037af4:
	bne _02037abc
	cmp r0, #0
	bhi _02037abc
	cmn ip, r3, lsl #1
	bcc _02037aa0
_02037b08:
	bne _02037abc
	cmp r2, #0
	bhi _02037abc
	b _02037aa0

	arm_func_start _dneq
_dneq:
	mov ip, #0x200000
	cmn ip, r1, lsl #1
	bcs _02037b80
	cmn ip, r3, lsl #1
	bcs _02037b94
_02037b2c:
	orrs ip, r3, r1
	bmi _02037b5c
	cmp r1, r3
	cmpeq r0, r2
	movne r0, #1
	moveq r0, #0
	bx lr
_02037b48:
	mov r0, #1
	mrs ip, cpsr
	bic ip, ip, #0x40000000
	msr cpsr_f, ip
	bx lr
_02037b5c:
	orr ip, r0, ip, lsl #1
	orrs ip, ip, r2
	moveq r0, #0
	bxeq lr
	cmp r3, r1
	cmpeq r2, r0
	movne r0, #1
	moveq r0, #0
	bx lr
_02037b80:
	bne _02037b48
	cmp r0, #0
	bhi _02037b48
	cmn ip, r3, lsl #1
	bcc _02037b2c
_02037b94:
	bne _02037b48
	cmp r2, #0
	bhi _02037b48
	b _02037b2c

	arm_func_start _fgr
_fgr:
	mov r3, #0xff000000
	cmp r3, r0, lsl #1
	cmpcs r3, r1, lsl #1
	bcc _02037bec
	cmp r0, #0
	bicmi r0, r0, #0x80000000
	rsbmi r0, r0, #0
	cmp r1, #0
	bicmi r1, r1, #0x80000000
	rsbmi r1, r1, #0
	cmp r0, r1
	movgt r0, #1
	movle r0, #0
	mrs ip, cpsr
	bicle ip, ip, #0x20000000
	orrgt ip, ip, #0x20000000
	msr cpsr_f, ip
	bx lr
_02037bec:
	mov r0, #0
	mrs ip, cpsr
	bic ip, ip, #0x20000000
	msr cpsr_f, ip
	bx lr

	arm_func_start _fleq
_fleq:
	mov r3, #0xff000000
	cmp r3, r0, lsl #1
	cmpcs r3, r1, lsl #1
	bcc _02037c50
	cmp r0, #0
	bicmi r0, r0, #0x80000000
	rsbmi r0, r0, #0
	cmp r1, #0
	bicmi r1, r1, #0x80000000
	rsbmi r1, r1, #0
	cmp r0, r1
	movle r0, #1
	movgt r0, #0
	mrs ip, cpsr
	orrgt ip, ip, #0x20000000
	bicgt ip, ip, #0x40000000
	bicle ip, ip, #0x20000000
	orrle ip, ip, #0x40000000
	msr cpsr_f, ip
	bx lr
_02037c50:
	mov r0, #0
	mrs ip, cpsr
	bic ip, ip, #0x40000000
	orr ip, ip, #0x20000000
	msr cpsr_f, ip
	bx lr

	arm_func_start _fls
_fls:
	mov r3, #0xff000000
	cmp r3, r0, lsl #1
	cmpcs r3, r1, lsl #1
	bcc _02037cb0
	cmp r0, #0
	bicmi r0, r0, #0x80000000
	rsbmi r0, r0, #0
	cmp r1, #0
	bicmi r1, r1, #0x80000000
	rsbmi r1, r1, #0
	cmp r0, r1
	movlt r0, #1
	movge r0, #0
	mrs ip, cpsr
	orrge ip, ip, #0x20000000
	biclt ip, ip, #0x20000000
	msr cpsr_f, ip
	bx lr
_02037cb0:
	mov r0, #0
	mrs ip, cpsr
	orr ip, ip, #0x20000000
	msr cpsr_f, ip
	bx lr

	arm_func_start _feq
_feq:
	mov r3, #0xff000000
	cmp r3, r0, lsl #1
	bcc _02037d18
	cmp r3, r1, lsl #1
	bcc _02037d18
	orr r3, r0, r1
	movs r3, r3, lsl #1
	moveq r0, #1
	bne _02037cf8
	mrs ip, cpsr
	orr ip, ip, #0x40000000
	msr cpsr_f, ip
	bx lr
_02037cf8:
	cmp r0, r1
	moveq r0, #1
	movne r0, #0
	mrs ip, cpsr
	orreq ip, ip, #0x40000000
	bicne ip, ip, #0x40000000
	msr cpsr_f, ip
	bx lr
_02037d18:
	mov r0, #0
	mrs ip, cpsr
	bic ip, ip, #0x40000000
	msr cpsr_f, ip
	bx lr
