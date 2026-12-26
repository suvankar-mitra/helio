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
        [N_STRUCT] = "struct", [N_INIT] = "init", [N_ARENA] = "arena",
        [N_TAG] = "tag", [N_MATCH_EXPR] = "match_expr", [N_MATCH_STMT] = "match_stmt", [N_ARM] = "arm",
        [N_TRY] = "try", [N_TUPLE] = "tuple", [N_DESTRUCT] = "destruct"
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
    return same(span, (Span){.data = name, .len = strlen(name)});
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
        p->primitives[i] = (Type){.kind = i, .name = {name, strlen(name), 0, 0, NULL}, .declared = true};
    }
    p->arena_type = (Type){.kind = T_ARENA, .name = {"arena", 5, 0, 0, NULL}, .declared = true};
    p->owner_type = (Type){.kind = T_OWNER, .name = {"arena_owner", 11, 0, 0, NULL}, .declared = true};
    /* `buffer` is an opaque builtin element type. Its owned handle is HView
       at the C boundary; mutable state itself lives in the arena. */
    Type *buffer = allocate(sizeof(*buffer));
    Field *hidden = allocate(sizeof(*hidden));
    *hidden = (Field){.name = {"_opaque", 7, 0, 0, NULL}, .type = &p->primitives[T_INT]};
    *buffer = (Type){.kind = T_STRUCT, .id = ++p->type_id,
                     .name = {"buffer", 6, 0, 0, NULL}, .fields = hidden,
                     .declared = true, .next = p->types};
    p->types = buffer;
    p->buffer_type = buffer;
    Module *root = allocate(sizeof(*root));
    root->source = p->input;
    root->path = (char *)p->input.path;
    root->alias = (char *)"root";
    p->modules = root;
    install_builtins(p);
}

Type *named_type(Program *p, Span name) {
    for (Type *type = p->generic_params; type; type = type->next)
        if (same(type->name, name)) return type;
    if (same(p->owner_type.name, name)) return &p->owner_type;
    if (same(p->arena_type.name, name)) return &p->arena_type;
    for (int i = T_VOID; i <= T_STRING; i++)
        if (same(p->primitives[i].name, name)) return &p->primitives[i];
    if (same(p->buffer_type->name, name)) return p->buffer_type;
    Module *module = module_for_source(p, name.source);
    for (Type *type = p->types; type; type = type->next)
        if (type->kind == T_STRUCT && !type->template &&
            type->module == module && same(type->name, name)) return type;
    Type *type = allocate(sizeof(*type));
    *type = (Type){.kind = T_STRUCT, .id = ++p->type_id, .name = name, .module = module, .next = p->types};
    p->types = type;
    return type;
}

Type *find_generic_struct(Program *p, Span name) {
    Module *module = module_for_source(p, name.source);
    for (Type *type = p->types; type; type = type->next)
        if (type->kind == T_STRUCT && !type->template && type->generic_params &&
            type->module == module && same(type->name, name)) return type;
    return NULL;
}

Type *declare_generic_type(Program *p, Span name) {
    if (is(name, "void") || is(name, "int") || is(name, "float") || is(name, "bool") ||
        is(name, "string") || is(name, "arena") || is(name, "arena_owner") ||
        is(name, "owned") || is(name, "view") || is(name, "option") ||
        is(name, "result") || is(name, "buffer"))
        error(p, name, "reserved type parameter name");
    unsigned count = 0;
    for (Type *type = p->generic_params; type; type = type->next) {
        if (same(type->name, name)) error(p, name, "duplicate type parameter");
        count++;
    }
    if (count == 8) error(p, name, "generic function supports at most 8 type parameters");
    Type *type = allocate(sizeof(*type));
    *type = (Type){.kind = T_GENERIC, .id = count, .name = name, .declared = true};
    Type **tail = &p->generic_params;
    while (*tail) tail = &(*tail)->next;
    *tail = type;
    return type;
}

bool type_uses_generic(Type *type, Type *parameter) {
    if (type == parameter) return true;
    if (type->template)
        for (unsigned i = 0; i < type->type_arg_count; i++)
            if (type_uses_generic(type->type_args[i], parameter)) return true;
    if (type->kind == T_ARRAY || type->kind == T_OPTION || type->kind == T_RESULT)
        return type_uses_generic(type->element, parameter) ||
               (type->failure && type_uses_generic(type->failure, parameter));
    return false;
}

bool type_has_generic(Type *type) {
    if (type->kind == T_GENERIC) return true;
    if (type->generic_params) return true;
    if (type->template)
        for (unsigned i = 0; i < type->type_arg_count; i++)
            if (type_has_generic(type->type_args[i])) return true;
    if (type->kind == T_ARRAY || type->kind == T_OPTION || type->kind == T_RESULT)
        return type_has_generic(type->element) ||
               (type->failure && type_has_generic(type->failure));
    return false;
}

Type *specialize_type(Program *p, Type *type, Type **arguments) {
    if (type->kind == T_GENERIC) return arguments[type->id];
    if (!type_has_generic(type)) return type;
    if (type->template) {
        Type *args[8];
        for (unsigned i = 0; i < type->type_arg_count; i++)
            args[i] = specialize_type(p, type->type_args[i], arguments);
        return instantiate_generic_struct(p, type->template, args, type->type_arg_count, type->name);
    }
    if (type->kind == T_ARRAY)
        return array_type(p, specialize_type(p, type->element, arguments), type->length);
    Type *element = specialize_type(p, type->element, arguments);
    Type *failure = type->failure ? specialize_type(p, type->failure, arguments) : NULL;
    return tagged_type(p, element, failure, type->name);
}

bool generic_value_type(Type *type, unsigned depth) {
    if (depth > 64 || type->kind == T_VOID || type_is_scoped(type))
        return false;
    if (type->kind == T_OWNER) return true;
    if (type->kind == T_ARRAY || type->kind == T_OPTION || type->kind == T_RESULT) {
        if (!generic_value_type(type->element, depth + 1)) return false;
        if (type->failure && !generic_value_type(type->failure, depth + 1)) return false;
    }
    if (type->kind == T_STRUCT) {
        Field *owner = NULL;
        for (Field *field = type->fields; field; field = field->next)
            if (field->type->kind == T_OWNER) owner = field;
        for (Field *field = type->fields; field; field = field->next) {
            if (owner && (field->type->kind == T_OWNED || field->type->kind == T_VIEW) &&
                same(field->lifetime_name, owner->name)) continue;
            if (!generic_value_type(field->type, depth + 1)) return false;
        }
    }
    return true;
}

static bool generic_struct_scoped_accepts(Type *base, Type *parameter) {
    Field *owner = NULL;
    for (Field *field = base->fields; field; field = field->next)
        if (field->type->kind == T_OWNER) owner = field;
    if (!owner) return false;
    bool used = false;
    for (Field *field = base->fields; field; field = field->next) {
        if (!type_uses_generic(field->type, parameter)) continue;
        if (field->type != parameter || !same(field->lifetime_name, owner->name)) return false;
        used = true;
    }
    return used;
}

static void fill_generic_struct_instance(Program *p, Type *type) {
    Type *base = type->template;
    Span site = type->name;
    if (!base->declared || !base->fields) return;
    if (!base->generic_params) error(p, site, "type is not generic");
    if (module_for_source(p, site.source) != base->module && !base->public)
        error(p, site, "private member '%.*s'", (int)site.len, site.data);
    unsigned arity = 0;
    for (Type *param = base->generic_params; param; param = param->next) arity++;
    if (type->type_arg_count != arity)
        error(p, site, "wrong number of type arguments: expected %u, got %u", arity,
              type->type_arg_count);
    Type *param = base->generic_params;
    for (unsigned i = 0; i < type->type_arg_count; i++, param = param->next) {
        Type *argument = type->type_args[i];
        if (type_has_generic(argument) || generic_value_type(argument, 0)) continue;
        if ((argument->kind == T_OWNED || argument->kind == T_VIEW) &&
            generic_struct_scoped_accepts(base, param)) continue;
        error(p, site, "generic struct type argument must be an unscoped value type or associated handle");
    }
    if (type->fields) return;
    Field **tail = &type->fields;
    for (Field *field = base->fields; field; field = field->next) {
        Field *copy = allocate(sizeof(*copy));
        *copy = *field;
        copy->type = specialize_type(p, field->type, type->type_args);
        copy->next = NULL;
        *tail = copy;
        tail = &copy->next;
    }
}

void finalize_generic_struct_instances(Program *p, Type *base) {
    for (Type *type = p->types; type; type = type->next)
        if (type->template == base) fill_generic_struct_instance(p, type);
}

Type *instantiate_generic_struct(Program *p, Type *base, Type **arguments,
                                  unsigned count, Span site) {
    if (base->declared && base->fields && !base->generic_params)
        error(p, site, "type is not generic");
    if (count > 8) error(p, site, "generic type supports at most 8 arguments");
    unsigned supplied = count;
    for (Type *param = base->generic_params; param; param = param->next) {
        if (param->id < supplied) continue;
        if (!param->default_type)
            error(p, site, "missing type argument for '%.*s'", (int)param->name.len, param->name.data);
        arguments[count++] = specialize_type(p, param->default_type, arguments);
    }
    if (count != supplied && !base->generic_params)
        error(p, site, "type is not generic");
    unsigned instances = 0;
    for (Type *type = p->types; type; type = type->next) {
        if (type->template != base) continue;
        if (!type_has_generic(type)) instances++;
        bool same_args = type->type_arg_count == count;
        for (unsigned i = 0; same_args && i < count; i++)
            if (type->type_args[i] != arguments[i]) same_args = false;
        if (same_args) return type;
    }
    bool concrete = true;
    for (unsigned i = 0; i < count; i++)
        if (type_has_generic(arguments[i])) concrete = false;
    if (concrete && instances >= 128)
        error(p, site, "generic struct specialization limit exceeded (128)");
    Type *type = allocate(sizeof(*type));
    *type = (Type){.kind = T_STRUCT, .id = ++p->type_id, .name = site,
                   .module = base->module, .public = base->public, .declared = true,
                   .template = base, .type_arg_count = count, .next = p->types};
    for (unsigned i = 0; i < count; i++) type->type_args[i] = arguments[i];
    p->types = type;
    fill_generic_struct_instance(p, type);
    return type;
}

Module *module_for_source(Program *p, const Source *source) {
    if (source == &p->input) {
        for (Module *module = p->modules; module; module = module->next)
            if (module->path == p->input.path || strcmp(module->path, p->input.path) == 0) return module;
    }
    for (Module *module = p->modules; module; module = module->next)
        if (&module->source == source) return module;
    return NULL;
}

Module *find_module(Program *p, Span name) {
    Module *found = NULL;
    for (Module *module = p->modules; module; module = module->next) {
        if (module_for_source(p, &p->input) == module) continue;
        Span alias = {.data = module->alias, .len = strlen(module->alias)};
        if (!same(alias, name)) continue;
        if (found) error(p, name, "ambiguous module name '%.*s'", (int)name.len, name.data);
        found = module;
    }
    if (!found) error(p, name, "unknown module '%.*s'", (int)name.len, name.data);
    return found;
}

Type *module_type(Program *p, Span module_name, Span name) {
    Module *module = find_module(p, module_name);
    for (Type *type = p->types; type; type = type->next)
        if (type->kind == T_STRUCT && !type->template &&
            type->module == module && same(type->name, name)) {
            if (type->declared && !type->public)
                error(p, name, "private member '%.*s'", (int)name.len, name.data);
            return type;
        }
    Type *type = allocate(sizeof(*type));
    *type = (Type){.kind = T_STRUCT, .id = ++p->type_id, .name = name, .module = module, .next = p->types};
    p->types = type;
    return type;
}

Span whole(Program *program) {
    return (Span){program->input.text.data, 0, 1, 1, &program->input};
}

#ifdef HELIO_HOSTED
HString h_f_render_diagnostic(HString path, int64_t line, int64_t col, HString message,
                              HString source, HString padding, int64_t width);
#endif

char *diagnostic(Program *program, Span span, const char *message) {
    const Source *source = span.source ? span.source : &program->input;
    const char *start = span.data;
    while (start > source->text.data && start[-1] != '\n') start--;
    size_t line_len = strcspn(start, "\r\n");
    size_t prefix_len = (size_t)(span.data - start);
    size_t width = line_len > prefix_len ? line_len - prefix_len : 0;
    if (width > span.len) width = span.len;
    if (!width) width = 1;
    char *padding = h_allocate(prefix_len);
    for (size_t i = 0; i < prefix_len; i++) padding[i] = start[i] == '\t' ? '\t' : ' ';
#ifdef HELIO_HOSTED
    HString rendered = h_f_render_diagnostic(h_string(source->path, strlen(source->path)),
        span.line, span.col, h_string(message, strlen(message)), h_string(start, line_len),
        h_string(padding, prefix_len), (int64_t)width);
    return (char *)rendered.data;
#else
    char *marks = h_allocate(width);
    memset(marks, '^', width);
    return format("%s:%d:%d: error: %s\n%.*s\n%s%s", source->path, span.line, span.col,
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

bool type_is_scoped(const Type *type) {
    return type->kind == T_ARENA || type->kind == T_OWNED || type->kind == T_VIEW || type->scoped_payload;
}

bool type_is_move_only(const Type *type) {
    return type->owner_field || type->kind == T_OWNER || type->kind == T_OWNED || type->owned_payload;
}

bool type_forbids_copy(const Type *type) {
    return type_is_scoped(type) || type->kind == T_OWNER || type->owner_field;
}

Type *tagged_type(Program *program, Type *element, Type *failure, Span span) {
    if (element->kind == T_ARENA || (failure && failure->kind == T_ARENA))
        error(program, span, "arena capability cannot be a tagged payload");
    if (element->kind == T_OWNER || (failure && failure->kind == T_OWNER))
        error(program, span, "arena owner cannot be a tagged payload");
    TypeKind kind = failure ? T_RESULT : T_OPTION;
    for (Type *type = program->types; type; type = type->next)
        if (type->kind == kind && type->element == element && type->failure == failure) return type;
    Type *type = allocate(sizeof(*type));
    *type = (Type){.kind = kind, .id = ++program->type_id, .name = span,
                   .element = element, .failure = failure, .declared = true, .next = program->types,
                   .scoped_payload = type_is_scoped(element) || (failure && type_is_scoped(failure)),
                   .owned_payload = type_is_move_only(element) || (failure && type_is_move_only(failure))};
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
        if (same(function->name, name) && (!function->math_private || name.source == &program->math))
            return function;
    return NULL;
}

void import_path(Program *p, Span path) {
    if (path.source != &p->input && !module_for_source(p, path.source))
        error(p, path, "invalid import path");
    Import *entry = allocate(sizeof(*entry));
    entry->owner = path.source;
    entry->path = path;
    entry->next = p->imports;
    p->imports = entry;
    load_import_module(p, entry);
}

void import_module(Program *p, Span name) {
    if (!is(name, "math")) error(p, name, "unknown module '%.*s'", (int)name.len, name.data);
    if (name.source != &p->input || p->math_import.data) error(p, name, "duplicate math import");
    p->math_import = name;
}

void require_new_function(Program *p, Span name) {
    Function *existing = find_function(p, name);
    if (!existing) return;
    if (name.source == &p->math && existing->name.source == &p->input) name = existing->name;
    error(p, name, "duplicate or reserved function name");
}

const char *math_constant(Program *p, Span name) {
    if (!p->math_import.data) return NULL;
    if (is(name, "PI")) return "H_MATH_PI";
    if (is(name, "E")) return "H_MATH_E";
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
    case SHL: return "<<";
    case SHR: return ">>";
    case IN: return "in";
    default: return kind < 128 ? format("%c", kind) : "token";
    }
}
