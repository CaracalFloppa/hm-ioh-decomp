/* ARM semihosting call 7: reads a character from the debugger's console. */
asm void sys_readc(void) {
    str lr, [sp, #-4]!
    mov r1, #0
    mov r0, #7
    swi 0x123456
    ldr pc, [sp], #4
}
