// CodeWarrior ARM runtime library, object ll_mul.o: long long multiplication: _ll_mul, and _ull_mul at the same
// address (the low 64 bits of a product are the same signed or unsigned: the setup utility's aoss.c calls _ull_mul, and
// IoH's call lands here).
// mwcc calls these helpers for the soft-float and 64-bit / division operators. The runtime's helpers are hand-written
// ARM assembly (no C source exists), so this is a .s; it assembles with mwasmarm to retail's bytes. Object name and
// link order: pokediamond's arm9.lsf; the entry and label names as its RUNTIME_ll_mul.s.
#include <asm/macros/function.inc>


	.text

	arm_func_start _ll_mul
	.global _ull_mul
_ull_mul:
_ll_mul:
	stmdb sp!, {r4, r5, lr}
	umull r5, r4, r0, r2
	mla r4, r0, r3, r4
	mla r4, r2, r1, r4
	mov r1, r4
	mov r0, r5
	ldmia sp!, {r4, r5, lr}
	bx lr
