// CodeWarrior ARM runtime library, object f_ftod.o: float to double conversion: _f2d.
// mwcc calls these helpers for the soft-float and 64-bit / division operators. The runtime's helpers are hand-written
// ARM assembly (no C source exists), so this is a .s; it assembles with mwasmarm to retail's bytes. Object name and
// link order: pokediamond's arm9.lsf; the entry and label names as its RUNTIME_f_ftod.s.
#include <asm/macros/function.inc>


	.text

	arm_func_start _f2d
_f2d:
	and r2, r0, #0x80000000
	mov ip, r0, lsr #0x17
	mov r3, r0, lsl #9
	ands ip, ip, #0xff
	beq _02038120
	cmp ip, #0xff
	beq _0203814c
_0203810c:
	add ip, ip, #0x380
	mov r0, r3, lsl #0x14
	orr r1, r2, r3, lsr #12
	orr r1, r1, ip, lsl #20
	bx lr
_02038120:
	cmp r3, #0
	bne _02038134
	mov r1, r2
	mov r0, #0
	bx lr
_02038134:
	mov r3, r3, lsr #1
	clz ip, r3
	movs r3, r3, lsl ip
	rsb ip, ip, #1
	add r3, r3, r3
	b _0203810c
_0203814c:
	cmp r3, #0
	bhi _02038164
	ldr r1, _02038170
	orr r1, r1, r2
	mov r0, #0
	bx lr
_02038164:
	mvn r0, #0
	bic r1, r0, #0x80000000
	bx lr
_02038170:
	.word 0x7FF00000
