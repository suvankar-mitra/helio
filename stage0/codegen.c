#include "helio_rt.h"
#include "helio.h"

#include <stdarg.h>

typedef struct ArenaScope {
    const char *name;
    Symbol *symbol;
    struct ArenaScope *outer;
    enum { CLEAN_LEXICAL, CLEAN_OWNER, CLEAN_FUNCTION, CLEAN_ITERATION } cleanup;
    Node *iteration;
} ArenaScope;

static const char function_text[] = "h_function_text";
static const char result_text[] = "h_result_text";
static const char result_owned[] = "h_result_owned";

typedef struct {
    const char *exit_label, *step_label;
    bool breaks, continues;
    ArenaScope *arena_boundary;
} Loop;

typedef struct {
    Program *program;
    Buffer *out;
    unsigned indent;
    Loop *loop;
    ArenaScope *arena;
    Function *function;
} Code;

static void line(Code *code, const char *pattern, ...) {
    va_list args, copy;
    va_start(args, pattern);
    va_copy(copy, args);
    int length = vsnprintf(NULL, 0, pattern, copy);
    va_end(copy);
    if (length < 0) h_fail("formatting failed");
    char *content = h_allocate((size_t)length);
    vsnprintf(content, (size_t)length + 1, pattern, args);
    va_end(args);
    append(code->out, "%*s%s\n", (int)(code->indent * 4), "", content);
}

#ifdef HELIO_HOSTED
HString h_f_emit_type(int64_t kind, HString name, int64_t id);
#endif

static void return_name_parts(Buffer *out, Type *shape) {
    if (shape->kind != T_TUPLE) {
        append(out, "%c", shape->kind == T_INT ? 'i' : shape->kind == T_FLOAT ? 'f' : 'b');
        return;
    }
    unsigned count = 0;
    for (Field *part = shape->fields; part; part = part->next) count++;
    append(out, "g%u_", count);
    for (Field *part = shape->fields; part; part = part->next) {
        return_name_parts(out, part->type);
        append(out, "_");
    }
    append(out, "e");
}

static const char *return_name(Type *shape) {
    Buffer out = {0};
    append(&out, "h_return_");
    return_name_parts(&out, shape);
    return out.data;
}

static const char *c_type(Type *type) {
    if (type->kind == T_TUPLE) return return_name(type);
#ifdef HELIO_HOSTED
    const char *name = type->kind == T_STRUCT ? type->name.data : "";
    size_t length = type->kind == T_STRUCT ? type->name.len : 0;
    return h_f_emit_type(type->kind, h_string(name, length), type->id).data;
#else
    static const char *names[] = {"void", "int64_t", "double", "bool", "HString"};
    if (type->kind < T_ARRAY) return names[type->kind];
    if (type->kind == T_STRUCT)
        return format("h_t_%.*s_%u", (int)type->name.len, type->name.data, type->id);
    if (type->kind == T_ARENA || type->kind == T_OWNER) return "HArena *";
    if (type->kind == T_OWNED || type->kind == T_VIEW) return "HView";
    if (type->kind == T_OPTION || type->kind == T_RESULT) return format("h_tagged_%u", type->id);
    return format("h_array_%u", type->id);
#endif
}

static const char *function_name(Function *function) {
    if (function->native) return function->native;
    if (function->template) {
        if (function->module && function->module->next)
            return format("h_m_%s_f_%.*s__spec_%u", function->module->alias,
                          (int)function->name.len, function->name.data, function->specialization_id);
        return format("h_f_%.*s__spec_%u", (int)function->name.len, function->name.data,
                      function->specialization_id);
    }
    if (function->module && function->module->next)
        return format("h_m_%s_f_%.*s", function->module->alias, (int)function->name.len, function->name.data);
    return format("h_f_%.*s", (int)function->name.len, function->name.data);
}

static const char *symbol_name(Symbol *symbol) {
    return format("h_v_%.*s_%u", (int)symbol->name.len, symbol->name.data, symbol->id);
}

/* A lexical arena wins.  Otherwise the checker associates temporary text in a
   capability-taking function with the innermost visible arena parameter. */
static const char *text_arena(Code *code) {
    for (ArenaScope *a = code->arena; a; a = a->outer)
        if (a->cleanup == CLEAN_LEXICAL) return a->name;
    for (Symbol *symbol = code->function->symbols; symbol; symbol = symbol->next)
        if (symbol->type->kind == T_ARENA) return symbol_name(symbol);
    return NULL;
}

static const char *field_name(Span name) {
    return format("h_m_%.*s", (int)name.len, name.data);
}

static const char *temp(Code *code) {
    return format("h_tmp_%u", ++code->program->temp_id);
}

static const char *save(Code *code, Type *type, const char *expression) {
    const char *name = temp(code);
    line(code, "%s %s = %s;", c_type(type), name, expression);
    return name;
}

static const char *quoted(const char *data, size_t len) {
    Buffer out = {0};
    append(&out, "\"");
    for (size_t i = 0; i < len; i++) {
        unsigned char ch = (unsigned char)data[i];
        if (ch == '\\' || ch == '"') append(&out, "\\%c", ch);
        else if (ch >= ' ' && ch <= '~' && ch != '?') append(&out, "%c", ch);
        else append(&out, "\\%03o", (unsigned)ch);
    }
    append(&out, "\"");
    return out.data;
}

static const char *trap(Code *code, Span span, const char *message) {
    const char *rendered = diagnostic(code->program, span, message);
    return quoted(rendered, strlen(rendered));
}

static const char *string_literal(Span span, bool delimited) {
    if (delimited) {
        span.data++;
        span.len -= 2;
    }
    char *data = h_allocate(span.len);
    size_t len = 0;
    for (size_t i = 0; i < span.len; i++) {
        char ch = span.data[i];
        if (ch == '\\') {
            ch = span.data[++i];
            switch (ch) {
            case 'n': ch = '\n'; break;
            case 'r': ch = '\r'; break;
            case 't': ch = '\t'; break;
            case '0': ch = 0; break;
            }
        }
        data[len++] = ch;
    }
    return format("h_string(%s, %zu)", quoted(data, len), len);
}

static const char *expression(Code *code, Node *node);
static void statement(Code *code, Node *node);
static void teardown(Code *code, ArenaScope *boundary);

static const char *freeze(Code *code, Node *node) {
    const char *result = expression(code, node);
    return save(code, node->type, result);
}

static bool owns_arena(Type *type) {
    return type->kind == T_OWNER || type->owner_field;
}

static const char *owner_slot(Type *type, const char *value) {
    return type->owner_field ? format("(%s).%s", value, field_name(type->owner_field->name)) : value;
}

static void discard(Code *code, Node *node) {
    if (node->type && owns_arena(node->type)) {
        if (node->kind != N_NAME) line(code, "h_arena_destroy(%s);", owner_slot(node->type, expression(code, node)));
        return;
    }
    const char *result = expression(code, node);
    if (result) line(code, "(void)(%s);", result);
}

static void track_owner(Code *code, const char *name, Symbol *symbol) {
    ArenaScope *scope = allocate(sizeof(*scope));
    *scope = (ArenaScope){name, symbol, code->arena, CLEAN_OWNER, NULL};
    code->arena = scope;
}

static void block(Code *code, Node *node, const char *result, bool returns) {
    ArenaScope *boundary = node == code->function->body ? NULL : code->arena;
    for (Node *item = node->a; item; item = item->next) {
        statement(code, item);
        if (item->stops) {
            code->arena = boundary;
            return;
        }
    }
    if (node->b) {
        if (node->b->stops || (!result && !returns)) {
            discard(code, node->b);
        } else {
            const char *value = expression(code, node->b);
            if (returns) {
                if (code->arena) value = save(code, node->b->type, value);
                teardown(code, NULL);
                line(code, "return %s;", value);
            } else line(code, "%s = %s;", result, value);
        }
    }
    if (!returns && !node->stops) teardown(code, boundary);
    code->arena = boundary;
}

static void conditional(Code *code, Node *node, const char *result) {
    const char *condition = freeze(code, node->a);
    line(code, "if (%s) {", condition);
    code->indent++;
    block(code, node->b, result, false);
    code->indent--;
    if (node->c) {
        line(code, "} else {");
        code->indent++;
        if (node->c->kind == N_BLOCK) block(code, node->c, result, false);
        else conditional(code, node->c, result);
        code->indent--;
    }
    line(code, "}");
}

static bool first_variant(Node *node) {
    return is(node->span, "some") || is(node->span, "ok");
}

static const char *variant_tag(Node *node) {
    return first_variant(node) ? "H_TAG_FIRST" : "H_TAG_SECOND";
}

static const char *variant_member(Node *node) {
    return first_variant(node) ? "first" : "second";
}

static const char *tag_constructor(Code *code, Node *node) {
    const char *type = c_type(node->type);
    const char *tag = variant_tag(node);
    if (!node->a) return format("(%s){.tag = %s}", type, tag);
    const char *value = expression(code, node->a);
    return format("(%s){.tag = %s, .payload = {.%s = %s}}", type, tag, variant_member(node), value);
}

static void match_arm(Code *code, Node *arm, const char *subject, const char *result) {
    code->indent++;
    if (arm->symbol) {
        const char *name = symbol_name(arm->symbol);
        line(code, "const %s %s = %s.payload.%s;", c_type(arm->symbol->type), name, subject, variant_member(arm));
        line(code, "(void)%s;", name);
    }
    block(code, arm->a, result, false);
    code->indent--;
}

static void match(Code *code, Node *node, const char *result) {
    const char *subject = freeze(code, node->a);
    Node *first = node->b;
    line(code, "if (%s.tag == %s) {", subject, variant_tag(first));
    match_arm(code, first, subject, result);
    line(code, "} else {");
    match_arm(code, first->next, subject, result);
    line(code, "}");
}

#ifdef HELIO_HOSTED
HString h_f_emit_binary(HString op, int64_t type, HString left, HString right, HString message,
                        HString arena);
HString h_f_emit_unit(HString types, HString declarations, HString functions, bool entry_int,
                      bool internal, bool math);
HString h_f_emit_interpolation_part(int64_t kind, HString value, HString storage);
HString h_f_emit_interpolation(HString parts, int64_t count, HString arena);
HString h_f_emit_memory_call(HString name, HString first, HString second, HString third,
                             HString element, HString message);
#endif

static const char *storage_destination(Code *code, Node *node) {
    // Explicit constructors already carry their destination as a source operand.
    if (node->collection_form == COLLECTION_EXPLICIT) return NULL;
    if (node->placement == STORAGE_EXPLICIT) return text_arena(code);
    if (node->placement == STORAGE_RESULT) return node->collection_form == COLLECTION_NONE ? result_text : result_owned;
    if (node->placement == STORAGE_ITERATION) {
        for (ArenaScope *scope = code->arena; scope; scope = scope->outer)
            if (scope->iteration == node->storage_iteration) return scope->name;
        h_fail("internal error: missing iteration storage");
    }
    return node->placement == STORAGE_FUNCTION ? function_text : NULL;
}

static const char *binary(Code *code, Node *node, int op, Type *type,
                          const char *left, const char *right) {
    Span span = node->span;
    bool arithmetic = op == '+' || op == '-' || op == '*' || op == '/' || op == '%';
    if (type->kind == T_INT && (op == SHL || op == SHR))
        return format("h_%s(%s, %s, %s)", op == SHL ? "shl" : "shr", left, right,
                      trap(code, span, op == SHL ? "integer overflow or invalid shift count" : "invalid shift count"));
    const char *message = type->kind == T_INT && arithmetic ?
        trap(code, span, op == '/' || op == '%' ? "integer division by zero or overflow" : "integer overflow") : "";
    const char *operator = spelling(op);
    const char *arena = storage_destination(code, node);
#ifdef HELIO_HOSTED
    return h_f_emit_binary(h_string(operator, strlen(operator)), type->kind,
        h_string(left, strlen(left)), h_string(right, strlen(right)),
        h_string(message, strlen(message)),
        h_string(arena ? arena : "", arena ? strlen(arena) : 0)).data;
#else
    if (type->kind == T_INT && arithmetic) {
        const char *helper = op == '+' ? "add" : op == '-' ? "sub" : op == '*' ? "mul" :
                             op == '/' ? "div" : "mod";
        return format("h_%s(%s, %s, %s)", helper, left, right, message);
    }
    if (type->kind == T_STRING) {
        if (op == '+') return arena ? format("h_concat_in(%s, %s, %s)", arena, left, right) :
            format("h_concat(%s, %s)", left, right);
        return format("(h_compare(%s, %s) %s 0)", left, right, operator);
    }
    return format("(%s %s %s)", left, operator, right);
#endif
}

static const char *index_expression(Code *code, Node *node, const char *array) {
    const char *index = expression(code, node->b);
    const char *message = trap(code, node->span, "array index out of bounds");
    return format("(%s).items[h_index(%s, %" PRId64 ", %s)]",
                  array, index, node->a->type->length, message);
}

static const char *place_in(Code *code, Node *node, const char **arena) {
    if (node->kind == N_NAME) return symbol_name(node->symbol);
    const char *base = place_in(code, node->a, arena);
    if (node->kind == N_FIELD) return format("(%s).%s", base, field_name(node->span));
    if (node->a->type->kind == T_OWNED) {
        base = save(code, node->a->type, base);
        if (arena) *arena = format("%s.arena", base);
        const char *index = freeze(code, node->b);
        const char *address = temp(code);
        line(code, "%s *%s = h_owned_at(%s, %s, %s);", c_type(node->type), address, base, index,
             trap(code, node->span, "owned index out of bounds"));
        return format("*%s", address);
    }
    const char *selected = index_expression(code, node, base);
    const char *address = temp(code);
    line(code, "%s *%s = &(%s);", c_type(node->type), address, selected);
    return format("*%s", address);
}

static const char *place(Code *code, Node *node) {
    return place_in(code, node, NULL);
}

static void copy_text(Code *code, Type *type, const char *slot, const char *destination);

static const char *memory_call(Code *code, Node *node, const char *name) {
    bool allocates = strcmp(name, "h_arena_fill") == 0;
    bool automatic = node->collection_form == COLLECTION_AUTOMATIC;
    const char *first = automatic ? storage_destination(code, node) : freeze(code, node->a);
    Node *offset = automatic ? node->a : node->a->next;
    const char *second = freeze(code, offset);
    const char *third = freeze(code, offset->next);
    if (automatic) copy_text(code, offset->next->type, third, first);
    const char *element = allocates ? c_type(node->type->element) : "";
    const char *message = trap(code, node->span,
        allocates ? "invalid arena allocation count" : "view slice out of bounds");
#ifdef HELIO_HOSTED
    const char *invocation = h_f_emit_memory_call(h_string(name, strlen(name)),
        h_string(first, strlen(first)), h_string(second, strlen(second)), h_string(third, strlen(third)),
        h_string(element, strlen(element)), h_string(message, strlen(message))).data;
#else
    const char *invocation = allocates ?
        format("%s(%s, %s, &%s, sizeof(%s), %s)",
               name, first, second, third, element, message) :
        format("%s(%s, %s, %s, %s)", name, first, second, third, message);
#endif
    return save(code, node->type, invocation);
}

static const char *call(Code *code, Node *node) {
    Buffer args = {0};
    const char *destination = storage_destination(code, node);
    const char *name = function_name(node->function);
    if (node->function->math_private) {
        line(code, "%s(%s);", name, trap(code, node->span, "isqrt requires a nonnegative integer"));
        return NULL;
    }
    if (node->function->native && (strcmp(name, "h_arena_fill") == 0 || strcmp(name, "h_view_slice") == 0))
        return memory_call(code, node, name);
    if (node->collection_form == COLLECTION_AUTOMATIC) {
        const char *capacity = node->a ? freeze(code, node->a) : NULL;
        return save(code, node->type, capacity ? format("%s(%s, %s)", name, destination, capacity) :
                                                 format("%s(%s)", name, destination));
    }
    if (node->function->native && strcmp(name, "h_array_capacity") == 0)
        return format("((int64_t)%s.capacity)", freeze(code, node->a));
    if (node->function->native && strcmp(name, "h_array_push") == 0) {
        const char *item = freeze(code, node->a->next);
        if (node->store_element)
            copy_text(code, node->a->next->type, item, format("%s.arena", place(code, node->a)));
        line(code, "h_array_push(&%s, &%s, %s);", place(code, node->a), item,
             trap(code, node->span, "array capacity overflow"));
        return NULL;
    }
    if (node->function->native && strcmp(name, "h_array_pop") == 0) {
        const char *result = temp(code);
        line(code, "%s %s;", c_type(node->type), result);
        line(code, "h_array_pop(&%s, &%s, %s);", place(code, node->a), result,
             trap(code, node->span, "cannot pop an empty array"));
        return result;
    }
    if (node->function->native && strcmp(name, "h_arena_relocate") == 0) {
        const char *source = freeze(code, node->a);
        const char *destination = freeze(code, node->a->next);
        line(code, "h_arena_relocate(%s, %s);", source, destination);
        return NULL;
    }
    if (node->function->native &&
        (strcmp(name, "h_text_byte_checked") == 0 || strcmp(name, "h_text_slice_checked") == 0 ||
         strcmp(name, "h_parse_int") == 0 || strcmp(name, "h_parse_float") == 0 ||
         strcmp(name, "h_read_line") == 0 || strcmp(name, "h_file_read_line") == 0)) {
        bool no_argument = strcmp(name, "h_read_line") == 0;
        const char *first = no_argument ? NULL : freeze(code, node->arguments[0]);
        const char *checked = temp(code);
        const char *result = save(code, node->type, "{0}");
        if (no_argument) {
            if (destination)
                line(code, "HCheckedString %s = h_read_line_in(%s);", checked, destination);
            else line(code, "HCheckedString %s = h_read_line();", checked);
        } else if (strcmp(name, "h_file_read_line") == 0) {
            if (destination)
                line(code, "HCheckedString %s = h_file_read_line_in(%s, %s);", checked, destination, first);
            else line(code, "HCheckedString %s = h_file_read_line(%s);", checked, first);
        } else if (strcmp(name, "h_text_byte_checked") == 0) {
            const char *second = freeze(code, node->arguments[1]);
            line(code, "HCheckedInt %s = h_text_byte_checked(%s, %s);", checked, first, second);
        } else if (strcmp(name, "h_text_slice_checked") == 0) {
            const char *second = freeze(code, node->arguments[1]);
            const char *third = freeze(code, node->arguments[2]);
            line(code, "HCheckedString %s = h_text_slice_checked(%s, %s, %s);", checked, first, second, third);
        } else if (strcmp(name, "h_parse_int") == 0) {
            line(code, "HCheckedInt %s = h_parse_int(%s);", checked, first);
        } else {
            line(code, "HCheckedFloat %s = h_parse_float(%s);", checked, first);
        }
        line(code, "%s.tag = %s.ok ? H_TAG_FIRST : H_TAG_SECOND;", result, checked);
        line(code, "%s.payload.first = %s.value;", result, checked);
        return result;
    }
    if (node->function->native &&
        (strcmp(name, "print") == 0 || strcmp(name, "println") == 0 ||
         strcmp(name, "eprint") == 0 || strcmp(name, "eprintln") == 0)) {
        static const char *suffixes[] = {"", "int", "float", "bool", "string"};
        Node *value = node->arguments[0];
        const char *arg = expression(code, value);
        bool error = name[0] == 'e';
        line(code, "h_%sprint_%s(%s);", error ? "e" : "", suffixes[value->type->kind], arg);
        if (strcmp(name, "println") == 0 || strcmp(name, "eprintln") == 0)
            line(code, "h_%snewline();", error ? "e" : "");
        return NULL;
    }
    size_t count = node->function->param_count;
    const char **values = count ? allocate(count * sizeof(*values)) : NULL;
    ArenaScope *boundary = code->arena;
    for (Node *arg = node->a; arg; arg = arg->next) {
        size_t index = arg->parameter->param_index;
        values[index] = freeze(code, node->arguments[index]);
        // A later argument may return early before the callee takes ownership.
        Type *type = node->arguments[index]->type;
        if (owns_arena(type)) track_owner(code, owner_slot(type, values[index]), NULL);
    }
    if (node->function->fresh_result) {
        if (!destination) h_fail("internal error: missing owned result destination");
        append(&args, "%s", destination);
    }
    else if (node->function->result_arena)
        append(&args, "%s", destination ? destination : "NULL");
    for (size_t i = 0; i < count; i++) {
        const char *value = values[i] ? values[i] : freeze(code, node->arguments[i]);
        append(&args, "%s%s", args.len ? ", " : "", value);
    }
    code->arena = boundary;
    const char *invocation = destination && node->function->native ?
        format("%s_in(%s, %s)", name, destination, args.data) :
        format("%s(%s)", name, args.data ? args.data : "");
    if (node->type->kind != T_VOID) return save(code, node->type, invocation);
    line(code, "%s;", invocation);
    return NULL;
}

static const char *interpolation(Code *code, Node *node) {
    Buffer parts = {0};
    const char *arena = storage_destination(code, node);
    int64_t count = 0;
    for (Node *part = node->a; part; part = part->next) {
        const char *value = expression(code, part);
        const char *storage = "";
        TypeKind kind = part->type->kind;
        if (kind == T_INT || kind == T_FLOAT) {
            storage = temp(code);
            line(code, "char %s[H_FORMAT_SIZE];", storage);
        }
#ifdef HELIO_HOSTED
        value = h_f_emit_interpolation_part(kind, h_string(value, strlen(value)),
                                           h_string(storage, strlen(storage))).data;
#else
        if (kind == T_INT || kind == T_FLOAT)
            value = format("h_format_%s(%s, %s)", kind == T_INT ? "int" : "float", storage, value);
        else if (kind == T_BOOL)
            value = format("h_format_bool(%s)", value);
#endif
        append(&parts, "%s%s", count++ ? ", " : "", save(code, node->type, value));
    }
#ifdef HELIO_HOSTED
    return h_f_emit_interpolation(h_string(parts.data, parts.len), count,
        h_string(arena ? arena : "", arena ? strlen(arena) : 0)).data;
#else
    return arena ? format("h_interpolate_in(%s, (HString[]){%s}, %" PRId64 ")", arena, parts.data, count) :
        format("h_interpolate((HString[]){%s}, %" PRId64 ")", parts.data, count);
#endif
}

/* Copy only the active text leaves of a saved value. Array lengths can be
   large, so emit a loop rather than expanding one assignment per element. */
static void copy_text(Code *code, Type *type, const char *slot, const char *destination) {
    if (!type->contains_text) return;
    if (type->kind == T_STRING) {
        line(code, "%s = h_result_copy(%s, %s);", slot, destination, slot);
    } else if (type->kind == T_ARRAY) {
        const char *i = temp(code);
        line(code, "for (size_t %s = 0; %s < %" PRId64 "; ++%s) {", i, i, type->length, i);
        code->indent++;
        copy_text(code, type->element, format("%s.items[%s]", slot, i), destination);
        code->indent--;
        line(code, "}");
    } else if (type->kind == T_STRUCT) {
        for (Field *field = type->fields; field; field = field->next)
            if (field->type->contains_text)
                copy_text(code, field->type, format("%s.%s", slot, field_name(field->name)), destination);
    } else if (type->kind == T_OPTION || type->kind == T_RESULT) {
        Type *payloads[] = {type->element, type->failure};
        for (unsigned i = 0; i < 2; i++) {
            if (!payloads[i] || !payloads[i]->contains_text) continue;
            line(code, "if (%s.tag == %s) {", slot, i ? "H_TAG_SECOND" : "H_TAG_FIRST");
            code->indent++;
            copy_text(code, payloads[i], format("%s.payload.%s", slot, i ? "second" : "first"), destination);
            code->indent--;
            line(code, "}");
        }
    }
}

static const char *raw_expression(Code *code, Node *node);

static const char *expression(Code *code, Node *node) {
    const char *value = raw_expression(code, node);
    if (!node->copy_result && !node->copy_element) return value;
    const char *destination = node->copy_result ? result_text : storage_destination(code, node);
    const char *copy = save(code, node->type, value);
    copy_text(code, node->type, copy, destination ? destination : "NULL");
    return copy;
}

static const char *raw_expression(Code *code, Node *node) {
    switch (node->kind) {
    case N_INT: {
        if (node->op == '-') return "INT64_MIN";
        if (node->op == '+') return "INT64_MAX";
        const char *digits = node->span.data;
        size_t len = node->span.len;
        while (len > 1 && *digits == '0') { digits++; len--; }
        return format("INT64_C(%.*s)", (int)len, digits);
    }
    case N_REAL:
        if (node->op == '-') return "(-DBL_MAX)";
        if (node->op == '+') return "DBL_MAX";
        return format("%a", strtod(node->span.data, NULL));
    case N_BOOL: return node->op == TRUE ? "true" : "false";
    case N_STRING: case N_TEXT: return string_literal(node->span, node->kind == N_STRING);
    case N_INTERPOLATION: return interpolation(code, node);
    case N_NAME:
        if (node->type->owner_field) {
            const char *source = symbol_name(node->symbol);
            const char *moved = save(code, node->type, source);
            line(code, "%s = NULL;", owner_slot(node->type, source));
            return moved;
        }
        if (node->type->kind == T_OWNER) return format("h_arena_take(&%s)", symbol_name(node->symbol));
        return node->symbol ? symbol_name(node->symbol) : math_constant(code->program, node->span);
    case N_CALL: return call(code, node);
    case N_TAG: return tag_constructor(code, node);
    case N_TRY: {
        const char *wrapped = freeze(code, node->a);
        line(code, "if (%s.tag != H_TAG_FIRST) {", wrapped);
        code->indent++;
        const char *failure;
        if (node->b) failure = expression(code, node->b);
        else {
            Type *target = code->function->result;
            failure = node->a->type->kind == T_OPTION ?
                format("(%s){.tag = H_TAG_SECOND}", c_type(target)) :
                format("(%s){.tag = H_TAG_SECOND, .payload = {.second = %s.payload.second}}",
                       c_type(target), wrapped);
        }
        Type *error = code->function->result->failure;
        if (!node->b && code->function->result_arena && error && error->contains_text) {
            failure = save(code, code->function->result, failure);
            copy_text(code, error, format("%s.payload.second", failure), result_text);
        } else if (code->arena) failure = save(code, code->function->result, failure);
        teardown(code, NULL);
        line(code, "return %s;", failure);
        code->indent--;
        line(code, "}");
        return format("%s.payload.first", wrapped);
    }
    case N_UNARY: {
        const char *value = expression(code, node->a);
        if (node->op == '-' && node->type->kind == T_INT)
            return binary(code, node, '-', node->type, "INT64_C(0)", value);
        if (node->op == '~') return format("(~%s)", value);
        return format("(%s(%s))", spelling(node->op), value);
    }
    case N_BINARY: {
        const char *left = freeze(code, node->a);
        if (node->op == AND || node->op == OR) {
            line(code, "if (%s%s) {", node->op == OR ? "!" : "", left);
            code->indent++;
            const char *right = expression(code, node->b);
            line(code, "%s = %s;", left, right);
            code->indent--;
            line(code, "}");
            return left;
        }
        const char *right = freeze(code, node->b);
        return binary(code, node, node->op, node->a->type, left, right);
    }
    case N_ASSIGN: {
        const char *arena = NULL;
        const char *target = place_in(code, node->a, node->store_element ? &arena : NULL);
        const char *address = temp(code);
        line(code, "%s *%s = &(%s);", c_type(node->a->type), address, target);
        const char *old = NULL;
        if (node->op != '=') old = save(code, node->type, format("*%s", address));
        const char *value = expression(code, node->b);
        if (owns_arena(node->a->type)) {
            value = save(code, node->a->type, value);
            line(code, "h_arena_destroy(%s);", owner_slot(node->a->type, format("*%s", address)));
        }
        if (old) value = binary(code, node, node->op == ADD_EQ ? '+' : '-', node->type, old, value);
        if (node->store_element) {
            const char *original = save(code, node->type, value);
            line(code, "*%s = %s;", address, original);
            copy_text(code, node->type, format("(*%s)", address), arena);
            return original;
        }
        line(code, "*%s = %s;", address, value);
        if (node->type->kind == T_VOID) return NULL;
        return format("*%s", address);
    }
    case N_ARRAY: case N_STRUCT: {
        ArenaScope *boundary = code->arena;
        const char *result = save(code, node->type, "{0}");
        if (node->type->owner_field) track_owner(code, owner_slot(node->type, result), NULL);
        unsigned index = 0;
        for (Node *item = node->a; item; item = item->next) {
            if (node->kind == N_ARRAY) {
                const char *value = expression(code, item);
                line(code, "%s.items[%u] = %s;", result, index++, value);
            } else {
                const char *value = expression(code, item->a);
                line(code, "%s.%s = %s;", result, field_name(item->span), value);
            }
        }
        code->arena = boundary;
        return result;
    }
    case N_INDEX: {
        const char *array = freeze(code, node->a);
        if (node->a->type->kind == T_ARRAY) return index_expression(code, node, array);
        const char *index = freeze(code, node->b);
        const char *result = temp(code);
        line(code, "%s %s;", c_type(node->type), result);
        line(code, "h_view_read(%s, %s, &%s, %s);", array, index, result,
             trap(code, node->span, "view index out of bounds"));
        return result;
    }
    case N_FIELD:
        if (node->a->type->owner_field) return place(code, node);
        if (node->a->type->kind == T_ARRAY) {
            discard(code, node->a);
            return format("INT64_C(%" PRId64 ")", node->a->type->length);
        } else {
            const char *base = expression(code, node->a);
            if (node->a->type->kind == T_STRING)
                return format("h_text_size(%s)", base);
            if (node->a->type->kind == T_OWNED || node->a->type->kind == T_VIEW)
                return format("((int64_t)(%s).len)", base);
            return format("(%s).%s", base, field_name(node->span));
        }
    case N_IF_STMT:
        conditional(code, node, NULL);
        return NULL;
    case N_MATCH_STMT:
        match(code, node, NULL);
        return NULL;
    case N_MATCH_EXPR: case N_IF_EXPR: {
        const char *result = NULL;
        if (node->type->kind != T_VOID) result = save(code, node->type, "{0}");
        if (node->kind == N_MATCH_EXPR) match(code, node, result);
        else conditional(code, node, result);
        return result;
    }
    default:
        h_fail("internal error: expected expression in codegen");
        return NULL;
    }
}

static Loop loop_labels(Code *code) {
    const char *id = temp(code);
    return (Loop){.exit_label = format("%s_exit", id), .step_label = format("%s_step", id),
                  .arena_boundary = code->arena};
}

static void teardown(Code *code, ArenaScope *boundary) {
    for (ArenaScope *arena = code->arena; arena != boundary; arena = arena->outer)
        if (arena->cleanup != CLEAN_LEXICAL || (!arena->symbol->borrow_source && !arena->symbol->moved))
            line(code, "h_arena_destroy(%s);", arena->name);
}

static void loop_body(Code *code, Node *node) {
    Loop labels = loop_labels(code);
    ArenaScope iteration = {.outer = code->arena, .cleanup = CLEAN_ITERATION, .iteration = node};
    if (node->needs_storage_arena) {
        iteration.name = format("h_iteration_%s", temp(code));
        line(code, "HArena *%s = h_arena_init();", iteration.name);
        code->arena = &iteration;
    }
    // A condition can exit an enclosing loop. Install this loop's jump
    // targets only after evaluating the condition, as in the checker.
    if (node->kind == N_LOOP) {
        const char *condition = freeze(code, node->a);
        line(code, "if (!(%s)) {", condition);
        code->indent++;
        teardown(code, labels.arena_boundary);
        line(code, "break;");
        code->indent--;
        line(code, "}");
    }
    Loop *outer = code->loop;
    code->loop = &labels;
    block(code, node->c, NULL, false);
    code->loop = outer;
    if (!node->c->stops) teardown(code, labels.arena_boundary);
    code->arena = labels.arena_boundary;
    if (labels.continues) line(code, "%s: ;", labels.step_label);
    code->indent--;
    line(code, "}");
    if (labels.breaks) line(code, "%s: ;", labels.exit_label);
}

typedef struct TupleSlot {
    Node *target;
    const char *snapshot;
    struct TupleSlot *next;
} TupleSlot;

static void snapshot_tuple(Code *code, Node *pattern, Node *rhs, TupleSlot ***tail) {
    Node *target = pattern->a, *source = rhs->a;
    for (; target && source; target = target->next, source = source->next) {
        if (target->kind == N_TUPLE) { snapshot_tuple(code, target, source, tail); continue; }
        TupleSlot *slot = allocate(sizeof(*slot));
        slot->target = target;
        slot->snapshot = freeze(code, source);
        **tail = slot;
        *tail = &slot->next;
    }
}

static void snapshot_shape(Code *code, Node *pattern, Type *shape, const char *record,
                           unsigned *index, TupleSlot ***tail) {
    Node *target = pattern->a;
    for (Field *part = shape->fields; part; part = part->next, target = target->next) {
        if (part->type->kind == T_TUPLE) {
            snapshot_shape(code, target, part->type, record, index, tail);
            continue;
        }
        TupleSlot *slot = allocate(sizeof(*slot));
        slot->target = target;
        slot->snapshot = save(code, part->type, format("%s.f%u", record, (*index)++));
        **tail = slot;
        *tail = &slot->next;
    }
}

static void snapshot_return(Code *code, Node *group, TupleSlot ***tail) {
    for (Node *item = group->a; item; item = item->next) {
        if (item->kind == N_TUPLE) { snapshot_return(code, item, tail); continue; }
        TupleSlot *slot = allocate(sizeof(*slot));
        slot->snapshot = freeze(code, item);
        **tail = slot;
        *tail = &slot->next;
    }
}

static void statement(Code *code, Node *node) {
    switch (node->kind) {
    case N_DESTRUCT: {
        TupleSlot *slots = NULL, **tail = &slots;
        if (node->b->kind == N_TUPLE) snapshot_tuple(code, node->a, node->b, &tail);
        else {
            const char *record = expression(code, node->b);
            unsigned index = 0;
            snapshot_shape(code, node->a, node->b->type, record, &index, &tail);
        }
        for (TupleSlot *slot = slots; slot; slot = slot->next) {
            if (is(slot->target->span, "_")) { line(code, "(void)%s;", slot->snapshot); continue; }
            const char *name = symbol_name(slot->target->symbol);
            if (node->op == '=') line(code, "%s = %s;", name, slot->snapshot);
            else line(code, "%s%s %s = %s;", node->mutable ? "" : "const ",
                      c_type(slot->target->symbol->type), name, slot->snapshot);
            line(code, "(void)%s;", name);
        }
        break;
    }
    case N_BIND: {
        const char *initial = expression(code, node->a);
        const char *name = symbol_name(node->symbol);
        bool owner = owns_arena(node->symbol->type);
        if (owner) track_owner(code, owner_slot(node->symbol->type, name), node->symbol);
        line(code, "%s%s %s = %s;", node->mutable || owner ? "" : "const ", c_type(node->symbol->type), name, initial);
        line(code, "(void)%s;", name);
        break;
    }
    case N_EXPR: discard(code, node->a); break;
    case N_IF_STMT: conditional(code, node, NULL); break;
    case N_MATCH_STMT: match(code, node, NULL); break;
    case N_BLOCK:
        line(code, "{");
        code->indent++;
        block(code, node, NULL, false);
        code->indent--;
        line(code, "}");
        break;
    case N_ARENA: {
        ArenaScope arena = {.name = symbol_name(node->symbol), .symbol = node->symbol, .outer = code->arena};
        line(code, "{");
        code->indent++;
        if (node->b) {
            line(code, "HArena *%s = %s;", arena.name, symbol_name(node->b->symbol));
            line(code, "(void)%s;", arena.name);
        } else line(code, "HArena *%s = h_arena_init();", arena.name);
        code->arena = &arena;
        block(code, node->a, NULL, false);
        if (!node->stops) teardown(code, arena.outer);
        code->arena = arena.outer;
        code->indent--;
        line(code, "}");
        break;
    }
    case N_LOOP: {
        line(code, "for (;;) {");
        code->indent++;
        loop_body(code, node);
        break;
    }
    case N_RANGE: {
        const char *first = freeze(code, node->a);
        const char *last = freeze(code, node->b);
        const char *index = symbol_name(node->symbol);
        line(code, "for (int64_t %s = %s; %s < %s; ++%s) {", index, first, index, last, index);
        code->indent++;
        loop_body(code, node);
        break;
    }
    case N_BREAK:
        code->loop->breaks = true;
        teardown(code, code->loop->arena_boundary);
        line(code, "goto %s;", code->loop->exit_label);
        break;
    case N_CONTINUE:
        code->loop->continues = true;
        teardown(code, code->loop->arena_boundary);
        line(code, "goto %s;", code->loop->step_label);
        break;
    case N_RETURN: {
        const char *value = NULL;
        if (node->a && node->a->kind == N_TUPLE) {
            TupleSlot *slots = NULL, **tail = &slots;
            Buffer values = {0};
            snapshot_return(code, node->a, &tail);
            for (TupleSlot *slot = slots; slot; slot = slot->next)
                append(&values, "%s%s", slot == slots ? "" : ", ", slot->snapshot);
            value = format("(%s){%s}", c_type(code->function->result), values.data);
        } else if (node->a) value = expression(code, node->a);
        if (node->a && node->a->stops) break;
        if (value && code->arena) value = save(code, node->a->type, value);
        teardown(code, NULL);
        if (value) line(code, "return %s;", value);
        else line(code, "return;");
        break;
    }
    default: h_fail("internal error: expected statement in codegen");
    }
}

static Symbol *parameter_symbol(Function *function, Span name) {
    for (Symbol *symbol = function->symbols; symbol; symbol = symbol->next)
        if (same(symbol->name, name)) return symbol;
    h_fail("internal error: missing C parameter");
    return NULL;
}


static void signature(Buffer *out, Function *function) {
    append(out, "%s %s(", c_type(function->result), function_name(function));
    if (function->fresh_result) append(out, "HArena *%s", result_owned);
    else if (function->result_arena) append(out, "HArena *%s", result_text);
    else if (!function->params) append(out, "void");
    for (Field *param = function->params; param; param = param->next) {
        Symbol *symbol = parameter_symbol(function, param->name);
        append(out, "%s%s %s", param == function->params && !function->result_arena && !function->fresh_result ? "" : ", ",
               c_type(param->type), symbol_name(symbol));
    }
    append(out, ")");
}

static void emit_return_fields(Buffer *out, Type *shape, unsigned *index) {
    for (Field *part = shape->fields; part; part = part->next) {
        if (part->type->kind == T_TUPLE) emit_return_fields(out, part->type, index);
        else append(out, "    %s f%u;\n", c_type(part->type), (*index)++);
    }
}

void generate(Program *program, Buffer *output) {
    Buffer types = {0}, declarations = {0}, functions = {0};
    Type **ordered = allocate(((size_t)program->order + 1) * sizeof(*ordered));
    for (Type *type = program->types; type; type = type->next) ordered[type->order] = type;
    bool tag_enum = false;
    for (int i = 1; i <= program->order; i++) {
        Type *type = ordered[i];
        /* `[T]` is a checker-only template marker, never a C type. */
        if (type->kind == T_ARRAY && type->length == 0) continue;
        bool tagged = type->kind == T_OPTION || type->kind == T_RESULT;
        if (tagged && !tag_enum) {
            append(&types, "typedef enum { H_TAG_FIRST, H_TAG_SECOND } HTag;\n\n");
            tag_enum = true;
        }
        append(&types, "typedef struct {\n");
        if (type->kind == T_ARRAY)
            append(&types, "    %s items[%" PRId64 "];\n", c_type(type->element), type->length);
        else if (tagged) {
            append(&types, "    HTag tag;\n    union {\n        %s first;\n", c_type(type->element));
            if (type->failure) append(&types, "        %s second;\n", c_type(type->failure));
            append(&types, "    } payload;\n");
        } else for (Field *field = type->fields; field; field = field->next)
            append(&types, "    %s %s;\n", c_type(field->type), field_name(field->name));
        append(&types, "} %s;\n\n", c_type(type));
    }
    for (Function *function = program->functions; function; function = function->next) {
        if (!function->body || function->result->kind != T_TUPLE ||
            (!function->template && is_specialization_template(function))) continue;
        bool emitted = false;
        for (Function *prior = program->functions; prior != function; prior = prior->next)
            if (prior->body && prior->result->kind == T_TUPLE &&
                (prior->template || !is_specialization_template(prior)) &&
                strcmp(c_type(prior->result), c_type(function->result)) == 0) emitted = true;
        if (emitted) continue;
        append(&types, "typedef struct {\n");
        unsigned index = 0;
        emit_return_fields(&types, function->result, &index);
        append(&types, "} %s;\n\n", c_type(function->result));
    }
    Code code = {.program = program, .out = &functions, .indent = 1};
    for (Function *function = program->functions; function; function = function->next) {
        if (!function->body || (!function->template && is_specialization_template(function))) continue;
        code.function = function;
        signature(&declarations, function);
        append(&declarations, ";\n");

        signature(&functions, function);
        append(&functions, " {\n");
        if (function->result_arena) line(&code, "(void)%s;", result_text);
        ArenaScope scratch = {.name = function_text, .cleanup = CLEAN_FUNCTION};
        if (function->needs_storage_arena) {
            line(&code, "HArena *%s = h_arena_init();", scratch.name);
            code.arena = &scratch;
        }
        for (Symbol *symbol = function->symbols; symbol; symbol = symbol->next)
            line(&code, "(void)%s;", symbol_name(symbol));
        for (Symbol *symbol = function->symbols; symbol; symbol = symbol->next)
            if (owns_arena(symbol->type))
                track_owner(&code, owner_slot(symbol->type, symbol_name(symbol)), symbol);
        block(&code, function->body, NULL,
              function->result->kind != T_VOID && function->result->kind != T_TUPLE);
        append(&functions, "}\n\n");
    }
    bool entry_int = program->entry->result->kind == T_INT;
#ifdef HELIO_HOSTED
    HString unit = h_f_emit_unit(h_string(types.data ? types.data : "", types.len),
        h_string(declarations.data, declarations.len), h_string(functions.data, functions.len),
        entry_int, program->internal, program->math_import.data != NULL);
    append(output, "%s", unit.data);
#else
    append(output, "#include \"helio_rt.h\"\n");
    if (program->internal) append(output, "#include \"helio_host.h\"\n");
    if (program->math_import.data) append(output, "#include \"helio_math.h\"\n");
    append(output, "\n%s%s\n%s", types.data ? types.data : "", declarations.data, functions.data);
    append(output, "int main(int argc, char **argv) {\n    h_start(argc, argv);\n");
    if (entry_int) append(output, "    return h_status(h_f_main());\n");
    else append(output, "    h_f_main();\n    return 0;\n");
    append(output, "}\n");
#endif
}
