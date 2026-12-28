// CodeWarrior ARM runtime library, object f_ftoi.o: float to int conversion: _ffix.
// mwcc calls these helpers for the soft-float and 64-bit / division operators. The runtime's helpers are hand-written
// ARM assembly (no C source exists), so this is a .s; it assembles with mwasmarm to retail's bytes. Object name and
// link order: pokediamond's arm9.lsf; the entry and label names as its RUNTIME_f_ftoi.s.
// The C prototypes of the helpers game code calls by name:
// Prototype: int _ffix(float x);
#include <asm/macros/function.inc>


	.text

	arm_func_start _ffix
_ffix:
	bic r1, r0, #0x80000000
	mov r2, #0x9e
	subs r2, r2, r1, lsr #23
	ble _0203819c
	mov r1, r1, lsl #8
	orr r1, r1, #0x80000000
	cmp r0, #0
	mov r0, r1, lsr r2
	rsbmi r0, r0, #0
	bx lr
_0203819c:
	mvn r0, r0, asr #31
	add r0, r0, #0x80000000
	bx lr
