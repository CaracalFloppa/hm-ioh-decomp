/* MSL's <stdio.h>: vendor/msl-include's copy, plus EOF, which its parts do not define
 * (GameSpy's ghttpPost.c compares ftell's result with it). */
#ifndef _C_STDIO_H
#define _C_STDIO_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio_api.h>
#include <file_pos.h>
#include <file_io.h>
#include <printf.h>
#include <scanf.h>

#ifndef EOF
#define EOF -1L
#endif

#ifdef __cplusplus
}
#endif

#endif
