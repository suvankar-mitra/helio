#include "helio_rt.h"
#include "helio.h"

#include <stdarg.h>

void *allocate(size_t len) {
    return memset(h_allocate(len), 0, len);
}

static char *vformat(const char *pattern, va_list args) {
    va_list copy;
    va_copy(copy, args);
    int length = vsnprintf(NULL, 0, pattern, copy);
    va_end(copy);
    if (length < 0) h_fail("formatting failed");
    char *result = h_allocate((size_t)length);
    vsnprintf(result, (size_t)length + 1, pattern, args);
    return result;
}

char *format(const char *pattern, ...) {
    va_list args;
    va_start(args, pattern);
    char *result = vformat(pattern, args);
    va_end(args);
    return result;
}

void append(Buffer *buffer, const char *pattern, ...) {
    va_list args, copy;
    va_start(args, pattern);
    va_copy(copy, args);
    int length = vsnprintf(NULL, 0, pattern, copy);
    va_end(copy);
    if (length < 0 || (size_t)length >= SIZE_MAX - buffer->len) h_fail("formatting failed");
    size_t needed = buffer->len + (size_t)length + 1;
    if (needed > buffer->capacity) {
        size_t capacity = needed <= SIZE_MAX / 2 ? needed * 2 : needed;
        char *data = h_allocate(capacity);
        if (buffer->len) memcpy(data, buffer->data, buffer->len);
        buffer->data = data;
        buffer->capacity = capacity;
    }
    vsnprintf(buffer->data + buffer->len, buffer->capacity - buffer->len, pattern, args);
    va_end(args);
    buffer->len += (size_t)length;
}

bool same(Span lhs, Span rhs) {
    return lhs.len == rhs.len && memcmp(lhs.data, rhs.data, lhs.len) == 0;
}

bool is(Span span, const char *name) {
    return same(span, (Span){name, strlen(name), 0, 0});
}

Span whole(Program *program) {
    return (Span){program->source, 0, 1, 1};
}

#ifdef HELIO_HOSTED
HString h_f_render_diagnostic(HString path, int64_t line, int64_t col, HString message,
                              HString source, HString padding, int64_t width);
#endif

char *diagnostic(Program *program, Span span, const char *message) {
    const char *start = span.data;
    while (start > program->source && start[-1] != '\n') start--;
    size_t line_len = strcspn(start, "\r\n");
    size_t prefix_len = (size_t)(span.data - start);
    size_t width = line_len > prefix_len ? line_len - prefix_len : 0;
    if (width > span.len) width = span.len;
    if (!width) width = 1;
    char *padding = h_allocate(prefix_len);
    for (size_t i = 0; i < prefix_len; i++) padding[i] = start[i] == '\t' ? '\t' : ' ';
#ifdef HELIO_HOSTED
    HString rendered = h_f_render_diagnostic(h_string(program->path, strlen(program->path)),
        span.line, span.col, h_string(message, strlen(message)), h_string(start, line_len),
        h_string(padding, prefix_len), (int64_t)width);
    return (char *)rendered.data;
#else
    char *marks = h_allocate(width);
    memset(marks, '^', width);
    return format("%s:%d:%d: error: %s\n%.*s\n%s%s", program->path, span.line, span.col,
                  message, (int)line_len, start, padding, marks);
#endif
}

void error(Program *program, Span span, const char *pattern, ...) {
    va_list args;
    va_start(args, pattern);
    char *message = vformat(pattern, args);
    va_end(args);
    h_fail(diagnostic(program, span, message));
}

Type *primitive(Program *program, TypeKind kind) {
    return &program->primitives[kind];
}

Type *array_type(Program *program, Type *element, int64_t length) {
    for (Type *type = program->types; type; type = type->next)
        if (type->kind == T_ARRAY && type->element == element && type->length == length) return type;
    Type *type = allocate(sizeof(*type));
    *type = (Type){.kind = T_ARRAY, .id = ++program->type_id, .element = element,
                   .length = length, .declared = true, .next = program->types};
    program->types = type;
    return type;
}

Field *find_field(Type *type, Span name) {
    for (Field *field = type->fields; field; field = field->next)
        if (same(field->name, name)) return field;
    return NULL;
}

Function *find_function(Program *program, Span name) {
    for (Function *function = program->functions; function; function = function->next)
        if (same(function->name, name)) return function;
    return NULL;
}
