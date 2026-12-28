/* Ends the program through sys_exit, a semihosting call for a debugger on the PC. mwcc compiles the tail call to
 * another file's function as "ldr ip, =sys_exit; bx ip". */
#ifdef __cplusplus
extern "C" {
#endif
extern void sys_exit(void);

void _ExitProcess(void)
{
    sys_exit();
}
#ifdef __cplusplus
}
#endif
