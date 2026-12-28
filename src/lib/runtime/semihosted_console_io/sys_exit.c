/* ARM semihosting call 0x18 (exit), for a debugger on the PC. It isn't a BIOS call. */
asm void sys_exit(void) {
    mov r1, #0
    mov r0, #0x18
    swi 0x123456
    mov pc, lr
}
