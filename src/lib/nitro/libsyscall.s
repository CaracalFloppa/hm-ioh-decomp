/* libsyscall.s: the ARM9 secure area, the start of the ARM9 module: NitroSDK's prebuilt libsyscall.a, whose one
 * object fills it. Library code. The secure area is 2 KB of filler with the 18 BIOS call veneers the SDK's SVC_*
 * functions name at fixed spots: each is a Thumb `swi N; bx lr` (VBlankIntrWait clears r2 first, Mod returns the
 * remainder from r1). No source for the object is public and its object name is not known, so this file stands for
 * the whole archive and is named after it. The veneers are written as code; the filler between them is not committed:
 * the build takes it from the extracted ROM (`.incbin` of ioh/extract/arm9/arm9.bin, the assembler runs in ioh/), so
 * the repository holds none of retail's filler bytes. Symbol names: ioh/config/arm9/symbols.txt. */
#include <asm/macros/function.inc>

	.text

	.incbin "extract/arm9/arm9.bin", 0x0, 0x94

	non_word_aligned_thumb_func_start BitUnPack
BitUnPack:
	swi 0x10
	bx lr
	thumb_func_end BitUnPack

	.incbin "extract/arm9/arm9.bin", 0x98, 0x70

	non_word_aligned_thumb_func_start RLUnCompReadNormalWrite8bit
RLUnCompReadNormalWrite8bit:
	swi 0x14
	bx lr
	thumb_func_end RLUnCompReadNormalWrite8bit

	.incbin "extract/arm9/arm9.bin", 0x10c, 0x5e

	non_word_aligned_thumb_func_start HuffUnCompReadByCallback
HuffUnCompReadByCallback:
	swi 0x13
	bx lr
	thumb_func_end HuffUnCompReadByCallback

	.incbin "extract/arm9/arm9.bin", 0x16e, 0x64

	non_word_aligned_thumb_func_start SVC_CpuSet
SVC_CpuSet:
	swi 0xb
	bx lr
	thumb_func_end SVC_CpuSet

	.incbin "extract/arm9/arm9.bin", 0x1d6, 0x7e

	non_word_aligned_thumb_func_start SoftReset
SoftReset:
	swi 0x0
	bx lr
	thumb_func_end SoftReset

	.incbin "extract/arm9/arm9.bin", 0x258, 0x5c

	non_word_aligned_thumb_func_start Sqrt
Sqrt:
	swi 0xd
	bx lr
	thumb_func_end Sqrt

	.incbin "extract/arm9/arm9.bin", 0x2b8, 0x60

	non_word_aligned_thumb_func_start GetCRC16
GetCRC16:
	swi 0xe
	bx lr
	thumb_func_end GetCRC16

	.incbin "extract/arm9/arm9.bin", 0x31c, 0x60

	non_word_aligned_thumb_func_start SVC_WaitByLoop
SVC_WaitByLoop:
	swi 0x3
	bx lr
	thumb_func_end SVC_WaitByLoop

	.incbin "extract/arm9/arm9.bin", 0x380, 0x5a

	non_word_aligned_thumb_func_start RLUnCompReadByCallbackWrite16bit
RLUnCompReadByCallbackWrite16bit:
	swi 0x15
	bx lr
	thumb_func_end RLUnCompReadByCallbackWrite16bit

	.incbin "extract/arm9/arm9.bin", 0x3de, 0x52

	non_word_aligned_thumb_func_start VBlankIntrWait
VBlankIntrWait:
	mov r2, #0
	swi 0x5
	bx lr
	thumb_func_end VBlankIntrWait

	.incbin "extract/arm9/arm9.bin", 0x436, 0x86

	non_word_aligned_thumb_func_start Div
Div:
	swi 0x9
	bx lr
	thumb_func_end Div

	.incbin "extract/arm9/arm9.bin", 0x4c0, 0x64

	non_word_aligned_thumb_func_start IsDebugger
IsDebugger:
	swi 0xf
	bx lr
	thumb_func_end IsDebugger

	.incbin "extract/arm9/arm9.bin", 0x528, 0x56

	non_word_aligned_thumb_func_start Mod
Mod:
	swi 0x9
	add r0, r1, #0
	bx lr
	thumb_func_end Mod

	.incbin "extract/arm9/arm9.bin", 0x584, 0x76

	non_word_aligned_thumb_func_start IntrWait
IntrWait:
	swi 0x4
	bx lr
	thumb_func_end IntrWait

	.incbin "extract/arm9/arm9.bin", 0x5fe, 0x6c

	non_word_aligned_thumb_func_start LZ77UnCompReadNormalWrite8bit
LZ77UnCompReadNormalWrite8bit:
	swi 0x11
	bx lr
	thumb_func_end LZ77UnCompReadNormalWrite8bit

	.incbin "extract/arm9/arm9.bin", 0x66e, 0x6c

	non_word_aligned_thumb_func_start CpuFastSet
CpuFastSet:
	swi 0xc
	bx lr
	thumb_func_end CpuFastSet

	.incbin "extract/arm9/arm9.bin", 0x6de, 0x50

	non_word_aligned_thumb_func_start LZ77UnCompReadByCallbackWrite16bit
LZ77UnCompReadByCallbackWrite16bit:
	swi 0x12
	bx lr
	thumb_func_end LZ77UnCompReadByCallbackWrite16bit

	.incbin "extract/arm9/arm9.bin", 0x732, 0x58

	non_word_aligned_thumb_func_start Halt
Halt:
	swi 0x6
	bx lr
	thumb_func_end Halt

	.incbin "extract/arm9/arm9.bin", 0x78e, 0x72
