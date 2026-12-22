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
void h_compiler_field_default(int64_t id, int64_t value);
bool h_compiler_has_function(int64_t start, int64_t width);
void h_compiler_function(int64_t start, int64_t width, int64_t params, int64_t result, int64_t body);
HString h_compiler_check_kind(int64_t handle);
int64_t h_compiler_check_child(int64_t handle, int64_t index);
HString h_compiler_check_text(int64_t handle);
HString h_compiler_check_op(int64_t handle);
void h_compiler_check_error(int64_t handle, HString message);
int64_t h_compiler_check_depth(bool enter);
int64_t h_compiler_check_primitive(int64_t kind);
int64_t h_compiler_check_type(int64_t handle, bool annotation);
void h_compiler_check_set_type(int64_t handle, int64_t type);
int64_t h_compiler_check_type_kind(int64_t handle);
HString h_compiler_check_type_name(int64_t handle);
int64_t h_compiler_check_element(int64_t handle);
int64_t h_compiler_check_array(int64_t handle, int64_t element, int64_t length);
int64_t h_compiler_check_binding(int64_t handle);
bool h_compiler_check_mutable(int64_t handle);
int64_t h_compiler_check_target(int64_t handle);
int64_t h_compiler_check_params(int64_t handle);
int64_t h_compiler_check_result(int64_t handle);
bool h_compiler_check_native(int64_t handle);
int64_t h_compiler_check_fields(int64_t handle);
int64_t h_compiler_check_field_next(int64_t handle);
int64_t h_compiler_check_field_type(int64_t handle);
HString h_compiler_check_field_name(int64_t handle);
int64_t h_compiler_check_default(int64_t handle);
int64_t h_compiler_check_argument(int64_t call, int64_t parameter);
void h_compiler_check_bind_argument(int64_t call, int64_t parameter, int64_t argument);
int64_t h_compiler_check_scope(void);
void h_compiler_check_restore_scope(int64_t scope);
int64_t h_compiler_check_bind_span(int64_t handle);
int64_t h_compiler_check_param_span(int64_t handle);
int64_t h_compiler_check_function_span(int64_t handle);
void h_compiler_check_span_error(int64_t handle, HString message);
bool h_compiler_check_duplicate(int64_t handle, int64_t boundary);
void h_compiler_check_declare(int64_t handle, int64_t type, bool mutable, int64_t owner);
bool h_compiler_check_is_var(int64_t handle);
void h_compiler_check_discard_if(int64_t handle);
int64_t h_compiler_check_body(int64_t handle);
void h_compiler_check_save_params(int64_t handle);
bool h_compiler_check_stops(int64_t handle);
void h_compiler_check_set_stops(int64_t handle, bool stops);
HString h_compiler_int_text(int64_t value);
HString h_compiler_emit(HString path, bool internal);
int64_t h_compiler_native(HString source, HString path, HString output, bool run, bool internal);
int64_t h_compiler_bootstrap(void);
int64_t h_compiler_usage(void);
HString h_compiler_version(void);

#endif
