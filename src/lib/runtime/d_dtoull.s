// CodeWarrior ARM runtime library, object d_dtoull.o: double to unsigned long long conversion: _ll_ufrom_d.
// mwcc calls these helpers for the soft-float and 64-bit / division operators. The runtime's helpers are hand-written
// ARM assembly (no C source exists), so this is a .s; it assembles with mwasmarm to retail's bytes. Object name and
// link order: pokediamond's arm9.lsf; the entry and label names as its RUNTIME_d_dtoull.s.
#include <asm/macros/function.inc>


	.text

	arm_func_start _ll_ufrom_d
_ll_ufrom_d:
	tst r1, #0x80000000
	bne _02036d20
	ldr r2, _02036d44
	subs r2, r2, r1, lsr #20
	blt _02036d38
	cmp r2, #0x40
	bge _02036d14
	mov ip, r1, lsl #0xb
	orr ip, ip, #0x80000000
	orr ip, ip, r0, lsr #21
	cmp r2, #0x20
	ble _02036cfc
	sub r2, r2, #0x20
	mov r1, #0
	mov r0, ip, lsr r2
	bx lr
_02036cfc:
	mov r3, r0, lsl #0xb
	mov r1, ip, lsr r2
	mov r0, r3, lsr r2
	rsb r2, r2, #0x20
	orr r0, r0, ip, lsl r2
	bx lr
_02036d14:
	mov r1, #0
	mov r0, #0
	bx lr
_02036d20:
	cmn r1, #0x100000
	cmpeq r0, #0
	bhi _02036d38
	mov r1, #0
	mov r0, #0
	bx lr
_02036d38:
	mvn r1, #0
	mvn r0, #0
	bx lr
_02036d44:
	.word 0x0000043E
