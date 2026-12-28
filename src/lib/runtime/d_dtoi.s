// CodeWarrior ARM runtime library, object d_dtoi.o: double to unsigned int conversion: _dfixu.
// mwcc calls these helpers for the soft-float and 64-bit / division operators. The runtime's helpers are hand-written
// ARM assembly (no C source exists), so this is a .s; it assembles with mwasmarm to retail's bytes. Object name and
// link order: pokediamond's arm9.lsf; the entry and label names as its RUNTIME_d_dtoi.s.
#include <asm/macros/function.inc>


	.text

	arm_func_start _dfixu
_dfixu:
	tst r1, #0x80000000
	bne _02036c9c
	ldr r2, _02036cb8
	subs r2, r2, r1, lsr #20
	blt _02036cb0
	cmp r2, #0x20
	bge _02036c94
	mov r3, r1, lsl #0xb
	orr r3, r3, #0x80000000
	orr r3, r3, r0, lsr #21
	mov r0, r3, lsr r2
	bx lr
_02036c94:
	mov r0, #0
	bx lr
_02036c9c:
	cmn r1, #0x100000
	cmpeq r0, #0
	movls r0, #0
	mvnhi r0, #0
	bx lr
_02036cb0:
	mvn r0, #0
	bx lr
_02036cb8:
	.word 0x0000041E
