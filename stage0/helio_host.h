#ifndef HELIO_HOST_H
#define HELIO_HOST_H

#include "helio_rt.h"

void h_compiler_parse_error(int64_t start, int64_t width, HString message);
int64_t h_compiler_parse_get(int64_t slot);
void h_compiler_parse_set(int64_t slot, int64_t value);
bool h_compiler_valid_float(int64_t start, int64_t width);
int64_t h_compiler_node(HString tag, int64_t start, int64_t width);
void h_compiler_node_children(int64_t id, int64_t a, int64_t b, int64_t c);
void h_compiler_node_link(int64_t id, int64_t next);
void h_compiler_node_detail(int64_t id, int64_t op, int64_t type, bool mutable);
void h_compiler_node_name(int64_t id, int64_t start, int64_t width);
void h_compiler_if_statement(int64_t id);
int64_t h_compiler_named_type(int64_t start, int64_t width);
int64_t h_compiler_array_type(int64_t element, int64_t length, int64_t start, int64_t width);
bool h_compiler_type_is_void(int64_t id);
bool h_compiler_type_declared(int64_t id);
void h_compiler_declare_type(int64_t id, int64_t start, int64_t width);
void h_compiler_type_fields(int64_t id, int64_t first);
bool h_compiler_has_field(int64_t first, int64_t start, int64_t width);
int64_t h_compiler_field(int64_t start, int64_t width, int64_t type);
void h_compiler_field_link(int64_t id, int64_t next);
bool h_compiler_has_function(int64_t start, int64_t width);
void h_compiler_function(int64_t start, int64_t width, int64_t params, int64_t result, int64_t body);
HString h_compiler_int_text(int64_t value);
HString h_compiler_emit(HString path, bool internal);
int64_t h_compiler_native(HString source, HString path, HString output, bool run, bool internal);
int64_t h_compiler_bootstrap(void);
int64_t h_compiler_usage(void);
HString h_compiler_version(void);

#endif
