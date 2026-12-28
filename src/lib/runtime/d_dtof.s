// CodeWarrior ARM runtime library, object d_dtof.o: double to float conversion: _d2f.
// mwcc calls these helpers for the soft-float and 64-bit / division operators. The runtime's helpers are hand-written
// ARM assembly (no C source exists), so this is a .s; it assembles with mwasmarm to retail's bytes. Object name and
// link order: pokediamond's arm9.lsf; the entry and label names as its RUNTIME_d_dtof.s.
#include <asm/macros/function.inc>


	.text

	arm_func_start _d2f
_d2f:
	and r2, r1, #0x80000000
	mov ip, r1, lsr #0x14
	bics ip, ip, #0x800
	beq _02036bd8
	mov r3, ip, lsl #0x15
	cmn r3, #0x200000
	bcs _02036bbc
	subs ip, ip, #0x380
	bls _02036be8
	cmp ip, #0xff
	bge _02036c58
	mov r1, r1, lsl #0xc
	orr r3, r2, r1, lsr #9
	orr r3, r3, r0, lsr #29
	movs r1, r0, lsl #3
	orr r0, r3, ip, lsl #23
	bxeq lr
	tst r1, #0x80000000
	bxeq lr
	movs r1, r1, lsl #1
	andeqs r1, r0, #1
	addne r0, r0, #1
	bx lr
_02036bbc:
	orrs r3, r0, r1, lsl #12
	bne _02036bd0
	mov r0, #0xff000000
	orr r0, r2, r0, lsr #1
	bx lr
_02036bd0:
	mvn r0, #0x80000000
	bx lr
_02036bd8:
	orrs r3, r0, r1, lsl #12
	bne _02036c50
	mov r0, r2
	bx lr
_02036be8:
	cmn ip, #0x17
	beq _02036c3c
	bmi _02036c50
	mov r1, r1, lsl #0xb
	orr r1, r1, #0x80000000
	mov r3, r1, lsr #8
	orr r3, r3, r0, lsr #29
	rsb ip, ip, #1
	movs r1, r0, lsl #3
	orr r0, r2, r3, lsr ip
	rsb ip, ip, #0x20
	mov r3, r3, lsl ip
	orrne r3, r3, #1
	movs r1, r3
	bxeq lr
	tst r1, #0x80000000
	bxeq lr
	movs r1, r1, lsl #1
	andeqs r1, r0, #1
	addne r0, r0, #1
	bx lr
_02036c3c:
	orr r0, r0, r1, lsl #12
	movs r1, r0
	mov r0, r2
	addne r0, r0, #1
	bx lr
_02036c50:
	mov r0, r2
	bx lr
_02036c58:
	mov r0, #0xff000000
	orr r0, r2, r0, lsr #1
	bx lr
