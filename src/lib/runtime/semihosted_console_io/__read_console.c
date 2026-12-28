/* Reads characters from the debugger's console into r1, at most the count at r2. A CR or LF ends it early, and the count
 * then becomes the number read. */
extern void sys_readc(void);

asm void __read_console(void) {
    stmdb sp!, {r3, r4, r5, r6, r7, lr}
    mov r6, r2
    ldr r5, [r6]
    mov r7, r1
    cmp r5, #0
    mov r4, #0
    bls @done
@loop:
    bl sys_readc
    and r1, r0, #0xff
    cmp r1, #0xd
    strb r0, [r7, r4]
    cmpne r1, #0xa
    addeq r0, r4, #1
    streq r0, [r6]
    beq @done
    add r4, r4, #1
    cmp r4, r5
    blo @loop
@done:
    mov r0, #0
    ldmia sp!, {r3, r4, r5, r6, r7, pc}
}
