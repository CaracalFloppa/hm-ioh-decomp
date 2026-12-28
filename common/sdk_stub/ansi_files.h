/* MSL's ansi_files.h (vendor/msl-include) and the declaration its copy lacks: ansi_files.c's
 * __flush_line_buffered_output_files, which direct_io.c's __fread calls before reading a line-buffered file. */
#ifndef STUB_ANSI_FILES_H
#define STUB_ANSI_FILES_H
#include "../../vendor/msl-include/ansi_files.h"
#ifdef __cplusplus
extern "C" {
#endif

int __flush_line_buffered_output_files(void);

#ifdef __cplusplus
}
#endif
#endif
