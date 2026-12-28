/* ARM semihosting call 3: writes the character at `ptr` to the debugger's console. */
asm void sys_writec(void *ptr) {
    str lr, [sp, #-4]!
    mov r1, r0
    mov r0, #3
    swi 0x123456
    ldr pc, [sp], #4
}
