/* MSL's buffer_io.h (vendor/msl-include) and the declarations its copy lacks: the buffer loader and the newline
 * converters of MSL's buffer_io.c, which direct_io.c's __fread calls, and the I/O result codes (MSL's
 * file_struc.h) both files test. */
#ifndef STUB_BUFFER_IO_H
#define STUB_BUFFER_IO_H
#include "../../vendor/msl-include/buffer_io.h"
#ifdef __cplusplus
extern "C" {
#endif

enum __io_results {
    __no_io_error,
    __io_error,
    __io_EOF
};

enum { __align_buffer, __dont_align_buffer };

void __convert_from_newlines(unsigned char* p, size_t* n);
void __convert_to_newlines(unsigned char* p, size_t* n);
int  __load_buffer(FILE* file, size_t* bytes_loaded, int alignment);

#ifdef __cplusplus
}
#endif
#endif
