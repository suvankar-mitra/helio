#ifndef HELIO_HOST_H
#define HELIO_HOST_H

#include "helio_rt.h"

int64_t h_compiler_text_size(HString text);
int64_t h_compiler_text_byte(HString text, int64_t index);
HString h_compiler_int_text(int64_t value);
HString h_compiler_emit(HString path, bool internal);
int64_t h_compiler_native(HString source, HString path, HString output, bool run, bool internal);
int64_t h_compiler_bootstrap(void);
int64_t h_compiler_usage(void);
HString h_compiler_version(void);

#endif
