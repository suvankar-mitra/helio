#include "helio_rt.h"
#include "helio.h"

#include <errno.h>
#include <math.h>
#include <stdarg.h>

void *allocate(size_t len) {
    return memset(h_allocate(len), 0, len);
}

#ifdef HELIO_HOSTED
typedef struct {
    void *record;
    HandleKind kind;
} Handle;

int64_t host_handle(HBuffer *handles, void *record, HandleKind kind) {
    if (!record) return 0;
    Handle entry = {record, kind};
    h_buffer_push(handles, &entry, sizeof(entry));
    return (int64_t)(handles->len / sizeof(entry));
}

void *host_record(const HBuffer *handles, int64_t id, HandleKind kind) {
    if (id == 0) return NULL;
    size_t count = handles->len / sizeof(Handle);
    if (id < 0 || (uint64_t)id > count) h_fail("internal error: invalid compiler handle");
    const Handle *entries = (const Handle *)handles->data;
    const Handle *entry = &entries[id - 1];
    if (entry->kind != kind) h_fail("internal error: wrong compiler handle type");
    return entry->record;
}

const char *node_kind_name(NodeKind kind) {
    static const char *const names[] = {
        [N_BLOCK] = "block", [N_BIND] = "bind", [N_EXPR] = "expr",
        [N_IF_STMT] = "if_stmt", [N_LOOP] = "loop", [N_RANGE] = "range",
        [N_BREAK] = "break", [N_CONTINUE] = "continue", [N_RETURN] = "return",
        [N_INT] = "int", [N_REAL] = "real", [N_STRING] = "string", [N_BOOL] = "bool",
        [N_NAME] = "name", [N_CALL] = "call", [N_IF_EXPR] = "if_expr",
        [N_TEXT] = "text", [N_INTERPOLATION] = "interpolation", [N_NAMED_ARG] = "named_arg",
        [N_UNARY] = "unary", [N_BINARY] = "binary", [N_ASSIGN] = "assign",
        [N_INDEX] = "index", [N_FIELD] = "field", [N_ARRAY] = "array",
        [N_STRUCT] = "struct", [N_INIT] = "init", [N_ARENA] = "arena"
    };
    return names[kind];
}
#endif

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
    if (length < 0) h_fail("formatting failed");
    h_buffer_reserve(buffer, (size_t)length + 1);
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

bool valid_float(Span span) {
    errno = 0;
    double value = strtod(span.data, NULL);
    return isfinite(value) && (errno != ERANGE || value != 0);
}

void init_program(Program *p) {
    static const char *names[] = {"void", "int", "float", "bool", "string"};
    for (int i = T_VOID; i <= T_STRING; i++) {
        const char *name = names[i];
        p->primitives[i] = (Type){.kind = i, .name = {name, strlen(name), 0, 0}, .declared = true};
    }
    p->arena_type = (Type){.kind = T_ARENA, .name = {"arena", 5, 0, 0}, .declared = true};
    install_builtins(p);
}

Type *named_type(Program *p, Span name) {
    for (int i = T_VOID; i <= T_STRING; i++)
        if (same(p->primitives[i].name, name)) return &p->primitives[i];
    for (Type *type = p->types; type; type = type->next)
        if (type->kind == T_STRUCT && same(type->name, name)) return type;
    Type *type = allocate(sizeof(*type));
    *type = (Type){.kind = T_STRUCT, .id = ++p->type_id, .name = name, .next = p->types};
    p->types = type;
    return type;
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

Type *scoped_type(Program *program, TypeKind kind, Type *element) {
    if (kind == T_ARENA) return &program->arena_type;
    for (Type *type = program->types; type; type = type->next)
        if (type->kind == kind && type->element == element) return type;
    Type *type = allocate(sizeof(*type));
    *type = (Type){.kind = kind, .element = element, .declared = true, .next = program->types};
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

const char *spelling(int kind) {
    switch (kind) {
    case END: return "end of file";
    case ID: return "identifier";
    case INTEGER: return "integer";
    case REAL: return "float";
    case STRING: return "string";
    case ARROW: return "->";
    case RANGE: return "..";
    case EQ: return "==";
    case NE: return "!=";
    case LE: return "<=";
    case GE: return ">=";
    case AND: return "&&";
    case OR: return "||";
    case ADD_EQ: return "+=";
    case SUB_EQ: return "-=";
    case IN: return "in";
    default: return kind < 128 ? format("%c", kind) : "token";
    }
}
