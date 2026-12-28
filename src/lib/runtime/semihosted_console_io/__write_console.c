/* Writes the *countp characters at `base` to the debugger's console, one semihosting call each. */
extern void sys_writec(void *ptr);

int __write_console(int a, char *base, unsigned int *countp) {
    unsigned int i;
    unsigned int n = *countp;

    for (i = 0; i < n; i++)
        sys_writec(base + i);
    return 0;
}
