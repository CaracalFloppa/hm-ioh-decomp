// CodeWarrior ARM runtime library, object f_ftou.o: float to unsigned int conversion: _ffixu.
// mwcc calls these helpers for the soft-float and 64-bit / division operators. The runtime's helpers are hand-written
// ARM assembly (no C source exists), so this is a .s; it assembles with mwasmarm to retail's bytes. Object name and
// link order: pokediamond's arm9.lsf; the entry and label names as its RUNTIME_f_ftou.s.
#include <asm/macros/function.inc>


	.text

	arm_func_start _ffixu
_ffixu:
	tst r0, #0x80000000
	bne _020381cc
	mov r1, #0x9e
	subs r1, r1, r0, lsr #23
	blt _020381e0
	mov r2, r0, lsl #8
	orr r0, r2, #0x80000000
	mov r0, r0, lsr r1
	bx lr
_020381cc:
	mov r2, #0xff000000
	cmp r2, r0, lsl #1
	movcs r0, #0
	mvncc r0, #0
	bx lr
_020381e0:
	mvn r0, #0
	bx lr
