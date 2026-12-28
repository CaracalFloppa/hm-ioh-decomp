#ifndef STUB_STDIO_H
#define STUB_STDIO_H
#ifndef _C_FILE_STRUC_H
/* An MSL source (src/lib/msl/printf.c) declares FILE from MSL's own file_struc.h first. */
typedef struct __stub_FILE FILE;
#endif
typedef unsigned long size_t;
#endif
