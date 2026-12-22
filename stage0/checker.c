#include "helio_rt.h"
#include "helio.h"

typedef struct {
    Program *program;
    Function *function;
    Symbol *scope, *boundary;
    unsigned loops, expression_depth;
} Check;

typedef struct {
    const char *name, *native;
    TypeKind result;
    unsigned argc;
    TypeKind args[5];
    bool internal;
} Builtin;

void install_builtins(Program *p) {
    static const Builtin builtins[] = {
        {"print", "print", T_VOID, 1, {T_VOID}, false},
        {"println", "println", T_VOID, 1, {T_VOID}, false},
        {"read_file", "h_read_file", T_STRING, 1, {T_STRING}, false},
        {"write_file", "h_write_file", T_VOID, 2, {T_STRING, T_STRING}, false},
        {"arg_count", "h_arg_count", T_INT, 0, {0}, false},
        {"arg_at", "h_arg_at", T_STRING, 1, {T_INT}, false},
        {"exit_code", "h_exit_code", T_VOID, 1, {T_INT}, false},
        {"compiler_text_size", "h_text_size", T_INT, 1, {T_STRING}, true},
        {"compiler_text_byte", "h_text_byte", T_INT, 2, {T_STRING, T_INT}, true},
        {"compiler_text_slice", "h_text_slice", T_STRING, 3, {T_STRING, T_INT, T_INT}, true},
        {"compiler_parse_error", "h_compiler_parse_error", T_VOID, 3, {T_INT, T_INT, T_STRING}, true},
        {"compiler_parse_get", "h_compiler_parse_get", T_INT, 1, {T_INT}, true},
        {"compiler_parse_set", "h_compiler_parse_set", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_valid_float", "h_compiler_valid_float", T_BOOL, 2, {T_INT, T_INT}, true},
        {"compiler_node", "h_compiler_node", T_INT, 3, {T_STRING, T_INT, T_INT}, true},
        {"compiler_node_children", "h_compiler_node_children", T_VOID, 4, {T_INT, T_INT, T_INT, T_INT}, true},
        {"compiler_node_link", "h_compiler_node_link", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_node_detail", "h_compiler_node_detail", T_VOID, 4, {T_INT, T_INT, T_INT, T_BOOL}, true},
        {"compiler_node_name", "h_compiler_node_name", T_VOID, 3, {T_INT, T_INT, T_INT}, true},
        {"compiler_if_statement", "h_compiler_if_statement", T_VOID, 1, {T_INT}, true},
        {"compiler_named_type", "h_compiler_named_type", T_INT, 2, {T_INT, T_INT}, true},
        {"compiler_array_type", "h_compiler_array_type", T_INT, 4, {T_INT, T_INT, T_INT, T_INT}, true},
        {"compiler_type_is_void", "h_compiler_type_is_void", T_BOOL, 1, {T_INT}, true},
        {"compiler_type_declared", "h_compiler_type_declared", T_BOOL, 1, {T_INT}, true},
        {"compiler_declare_type", "h_compiler_declare_type", T_VOID, 3, {T_INT, T_INT, T_INT}, true},
        {"compiler_type_fields", "h_compiler_type_fields", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_has_field", "h_compiler_has_field", T_BOOL, 3, {T_INT, T_INT, T_INT}, true},
        {"compiler_field", "h_compiler_field", T_INT, 3, {T_INT, T_INT, T_INT}, true},
        {"compiler_field_link", "h_compiler_field_link", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_has_function", "h_compiler_has_function", T_BOOL, 2, {T_INT, T_INT}, true},
        {"compiler_function", "h_compiler_function", T_VOID, 5, {T_INT, T_INT, T_INT, T_INT, T_INT}, true},
        {"compiler_int_text", "h_compiler_int_text", T_STRING, 1, {T_INT}, true},
        {"compiler_emit", "h_compiler_emit", T_STRING, 2, {T_STRING, T_BOOL}, true},
        {"compiler_native", "h_compiler_native", T_INT, 5,
         {T_STRING, T_STRING, T_STRING, T_BOOL, T_BOOL}, true},
        {"compiler_bootstrap", "h_compiler_bootstrap", T_INT, 0, {0}, true},
        {"compiler_usage", "h_compiler_usage", T_INT, 0, {0}, true},
        {"compiler_version", "h_compiler_version", T_STRING, 0, {0}, true}
    };
    for (size_t i = 0; i < sizeof(builtins) / sizeof(builtins[0]); i++) {
        const Builtin *builtin = &builtins[i];
        if (builtin->internal && !p->internal) continue;
        Function *function = allocate(sizeof(*function));
        *function = (Function){
            .name = {builtin->name, strlen(builtin->name), 0, 0},
            .result = primitive(p, builtin->result), .native = builtin->native, .next = p->functions
        };
        p->functions = function;
        Field **tail = &function->params;
        for (unsigned arg = 0; arg < builtin->argc; arg++) {
            *tail = allocate(sizeof(**tail));
            (*tail)->type = primitive(p, builtin->args[arg]);
            tail = &(*tail)->next;
        }
    }
}

static const char *type_name(Type *type) {
    if (type->kind == T_ARRAY)
        return format("[%s; %" PRId64 "]", type_name(type->element), type->length);
    return format("%.*s", (int)type->name.len, type->name.data);
}

#ifndef HELIO_HOSTED
static const char *seed_rule(const char *operation, int lhs, int rhs, bool flag) {
    if (strcmp(operation, "type") == 0) return flag ? "" : "type mismatch";
    if (strcmp(operation, "assign") == 0) return flag ? "" : "cannot assign through a val binding";
    if (strcmp(operation, "duplicate") == 0) return flag ? "duplicate binding" : "";
    if (strcmp(operation, "arity") == 0) return flag ? "" : "wrong argument count";
    if (strcmp(operation, "print") == 0)
        return lhs >= T_INT && lhs <= T_STRING ? "" : "print expects a primitive value";
    if (strcmp(operation, "unary !") == 0) return lhs == T_BOOL ? "" : "expected bool operand";
    if (strcmp(operation, "unary +") == 0 || strcmp(operation, "unary -") == 0)
        return lhs == T_INT || lhs == T_FLOAT ? "" : "expected numeric operand";
    if (!flag) return "type mismatch";
    bool numeric = lhs == T_INT || lhs == T_FLOAT;
    if (strcmp(operation, "+") == 0 && lhs == T_STRING) return "";
    if (strcmp(operation, "&&") == 0 || strcmp(operation, "||") == 0)
        return lhs == T_BOOL ? "" : "logical operator requires bool operands";
    if (strcmp(operation, "==") == 0 || strcmp(operation, "!=") == 0)
        return lhs >= T_INT && lhs <= T_STRING ? "" : "equality requires primitive operands";
    if (strcmp(operation, "<") == 0 || strcmp(operation, ">") == 0 ||
        strcmp(operation, "<=") == 0 || strcmp(operation, ">=") == 0)
        return numeric || lhs == T_STRING ? "" : "ordering requires numbers or strings";
    if (strcmp(operation, "%") == 0)
        return rhs == T_INT ? "" : "remainder requires int operands";
    return numeric ? "" : "arithmetic requires numeric operands";
}
#else
HString h_f_check_rule(HString operation, int64_t lhs, int64_t rhs, bool flag);
int64_t h_f_scope_index(HString names, HString wanted);
#endif

static const char *rule(const char *operation, Type *lhs, Type *rhs, bool flag) {
    int left = lhs ? lhs->kind : T_VOID;
    int right = rhs ? rhs->kind : T_VOID;
#ifdef HELIO_HOSTED
    return h_f_check_rule(h_string(operation, strlen(operation)), left, right, flag).data;
#else
    return seed_rule(operation, left, right, flag);
#endif
}

static void require_type(Check *ctx, Span span, Type *actual, Type *expected) {
    const char *reason = rule("type", actual, expected, actual == expected);
    if (*reason) error(ctx->program, span, "%s: expected %s, got %s",
                       reason, type_name(expected), type_name(actual));
}

static Symbol *lookup(Symbol *first, Symbol *end, Span name) {
#ifdef HELIO_HOSTED
    if (first == end) return NULL;
    Buffer snapshot = {0};
    for (Symbol *symbol = first; symbol != end; symbol = symbol->next)
        append(&snapshot, "%.*s\n", (int)symbol->name.len, symbol->name.data);
    int64_t index = h_f_scope_index(h_string(snapshot.data, snapshot.len), h_string(name.data, name.len));
    if (index < 0) return NULL;
    for (Symbol *symbol = first; symbol != end; symbol = symbol->next)
        if (index-- == 0) return symbol;
    h_fail("internal error: invalid scope index");
#else
    for (Symbol *symbol = first; symbol != end; symbol = symbol->next)
        if (same(symbol->name, name)) return symbol;
#endif
    return NULL;
}

static Symbol *bind(Check *ctx, Span name, Type *type, bool mutable) {
    bool duplicate = lookup(ctx->scope, ctx->boundary, name) != NULL;
    const char *reason = rule("duplicate", type, NULL, duplicate);
    if (*reason) error(ctx->program, name, "%s", reason);
    if (type->kind == T_VOID) error(ctx->program, name, "binding cannot have type void");
    Symbol *symbol = allocate(sizeof(*symbol));
    *symbol = (Symbol){name, type, mutable, ++ctx->program->symbol_id, ctx->scope};
    ctx->scope = symbol;
    return symbol;
}

static Type *value(Check *ctx, Node *node);
static void statement(Check *ctx, Node *node);

static Type *block_type(Check *ctx, Node *block, bool function_body, bool wants_value) {
    Check inner = *ctx;
    if (!function_body) inner.boundary = inner.scope;
    for (Node *item = block->a; item; item = item->next) {
        statement(&inner, item);
        if (item->stops) block->stops = true;
    }
    Type *type = primitive(ctx->program, T_VOID);
    if (block->b) {
        if (!wants_value && block->b->kind == N_IF_EXPR) {
            block->b->kind = N_IF_STMT;
            statement(&inner, block->b);
        } else {
            type = value(&inner, block->b);
        }
        if (block->b->stops) block->stops = true;
    }
    return block->type = type;
}

static Type *conditional_type(Check *ctx, Node *node, bool wants_value) {
    Program *p = ctx->program;
    require_type(ctx, node->a->span, value(ctx, node->a), primitive(p, T_BOOL));
    Type *yes = block_type(ctx, node->b, false, wants_value);
    if (!node->c) {
        if (wants_value) error(p, node->span, "if expression requires an else branch");
        return node->type = primitive(p, T_VOID);
    }
    Type *no = node->c->kind == N_BLOCK ? block_type(ctx, node->c, false, wants_value) :
                                          conditional_type(ctx, node->c, wants_value);
    node->stops = node->b->stops && node->c->stops;
    if (!wants_value) return node->type = primitive(p, T_VOID);
    if (!node->b->stops && !node->c->stops) require_type(ctx, node->c->span, no, yes);
    return node->type = node->b->stops ? no : yes;
}

static Type *binary_type(Check *ctx, Span span, int op, Type *left, Type *right) {
    const char *reason = rule(spelling(op), left, right, left == right);
    if (*reason) {
        if (left != right) require_type(ctx, span, right, left);
        error(ctx->program, span, "%s", reason);
    }
    switch (op) {
    case EQ: case NE: case '<': case '>': case LE: case GE: case AND: case OR:
        return primitive(ctx->program, T_BOOL);
    default:
        return left;
    }
}

static Type *call(Check *ctx, Node *node) {
    Program *p = ctx->program;
    Function *target = find_function(p, node->span);
    if (!target) error(p, node->span, "undefined function '%.*s'", (int)node->span.len, node->span.data);
    node->function = target;
    Field *parameter = target->params;
    Node *arg = node->a;
    for (; arg && parameter; arg = arg->next, parameter = parameter->next) {
        Type *actual = value(ctx, arg);
        if (target->native && parameter->type->kind == T_VOID) {
            const char *reason = rule("print", actual, NULL, false);
            if (*reason) error(p, arg->span, "%s", reason);
        } else {
            require_type(ctx, arg->span, actual, parameter->type);
        }
    }
    const char *reason = rule("arity", NULL, NULL, !arg && !parameter);
    if (*reason) error(p, node->span, "%s", reason);
    return target->result;
}

static Type *aggregate(Check *ctx, Node *node) {
    Program *p = ctx->program;
    if (node->kind == N_ARRAY) {
        if (!node->a) error(p, node->span, "empty array literals are unsupported");
        Type *element = value(ctx, node->a);
        if (element->kind == T_VOID) error(p, node->a->span, "array element cannot be void");
        int64_t length = 1;
        for (Node *item = node->a->next; item; item = item->next) {
            require_type(ctx, item->span, value(ctx, item), element);
            length++;
        }
        Type *type = array_type(p, element, length);
        if (!type->name.data) type->name = node->span;
        return type;
    }
    Type *type = node->annotation;
    if (type->kind != T_STRUCT) error(p, node->span, "expected a struct type");
    for (Node *item = node->a; item; item = item->next) {
        Field *field = find_field(type, item->span);
        if (!field) error(p, item->span, "unknown struct field");
        for (Node *previous = node->a; previous != item; previous = previous->next)
            if (same(previous->span, item->span)) error(p, item->span, "duplicate field initializer");
        require_type(ctx, item->a->span, value(ctx, item->a), field->type);
    }
    for (Field *field = type->fields; field; field = field->next) {
        bool found = false;
        for (Node *item = node->a; item; item = item->next)
            if (same(item->span, field->name)) found = true;
        if (!found) error(p, node->span, "missing field '%.*s'", (int)field->name.len, field->name.data);
    }
    return type;
}

static Symbol *assignment_root(Node *node) {
    while (node->kind == N_INDEX || (node->kind == N_FIELD && node->a->type->kind == T_STRUCT))
        node = node->a;
    return node->kind == N_NAME ? node->symbol : NULL;
}

static Type *value(Check *ctx, Node *node) {
    Program *p = ctx->program;
    if (++ctx->expression_depth > 1024) error(p, node->span, "expression nesting exceeds 1024 nodes");
    Type *type = NULL;
    switch (node->kind) {
    case N_INT: type = primitive(p, T_INT); break;
    case N_REAL: type = primitive(p, T_FLOAT); break;
    case N_BOOL: type = primitive(p, T_BOOL); break;
    case N_STRING: type = primitive(p, T_STRING); break;
    case N_NAME:
        node->symbol = lookup(ctx->scope, NULL, node->span);
        if (!node->symbol)
            error(p, node->span, "undefined binding '%.*s'", (int)node->span.len, node->span.data);
        type = node->symbol->type;
        break;
    case N_CALL:
        type = call(ctx, node);
        break;
    case N_IF_EXPR:
        type = conditional_type(ctx, node, true);
        break;
    case N_ARRAY: case N_STRUCT:
        type = aggregate(ctx, node);
        break;
    case N_INDEX: {
        Type *base = value(ctx, node->a);
        if (base->kind != T_ARRAY) error(p, node->span, "indexing requires an array");
        require_type(ctx, node->b->span, value(ctx, node->b), primitive(p, T_INT));
        type = base->element;
        break;
    }
    case N_FIELD: {
        Type *base = value(ctx, node->a);
        if (base->kind == T_ARRAY && is(node->span, "len")) {
            type = primitive(p, T_INT);
        } else {
            Field *field = find_field(base, node->span);
            if (!field) error(p, node->span, "unknown field '%.*s'", (int)node->span.len, node->span.data);
            type = field->type;
        }
        break;
    }
    case N_UNARY: {
        type = value(ctx, node->a);
        const char *reason = rule(format("unary %s", spelling(node->op)), type, NULL, false);
        if (*reason) error(p, node->span, "%s", reason);
        break;
    }
    case N_BINARY: {
        Type *left = value(ctx, node->a);
        Type *right = value(ctx, node->b);
        type = binary_type(ctx, node->span, node->op, left, right);
        break;
    }
    case N_ASSIGN: {
        Type *target = value(ctx, node->a);
        Symbol *root = assignment_root(node->a);
        if (!root) error(p, node->span, "expected an assignable binding, field, or element");
        const char *reason = rule("assign", target, NULL, root->mutable);
        if (*reason) error(p, node->span, "%s", reason);
        Type *actual = value(ctx, node->b);
        if (node->op != '=') binary_type(ctx, node->span, node->op == ADD_EQ ? '+' : '-', target, actual);
        require_type(ctx, node->span, actual, target);
        type = target;
        break;
    }
    default:
        h_fail("internal error: expected value");
    }
    ctx->expression_depth--;
    return node->type = type;
}

static void statement(Check *ctx, Node *node) {
    Program *p = ctx->program;
    switch (node->kind) {
    case N_BIND: {
        Type *actual = value(ctx, node->a);
        if (node->annotation) require_type(ctx, node->a->span, actual, node->annotation);
        node->symbol = bind(ctx, node->span, actual, node->mutable);
        break;
    }
    case N_BLOCK:
        block_type(ctx, node, false, false);
        break;
    case N_EXPR:
        if (node->a->kind == N_IF_EXPR) {
            node->a->kind = N_IF_STMT;
            conditional_type(ctx, node->a, false);
        } else {
            value(ctx, node->a);
        }
        node->stops = node->a->stops;
        break;
    case N_IF_STMT:
        conditional_type(ctx, node, false);
        break;
    case N_LOOP: case N_RANGE: {
        Check inner = *ctx;
        inner.loops++;
        inner.boundary = inner.scope;
        if (node->kind == N_LOOP) {
            require_type(ctx, node->a->span, value(ctx, node->a), primitive(p, T_BOOL));
        } else {
            Type *integer_type = primitive(p, T_INT);
            require_type(ctx, node->a->span, value(ctx, node->a), integer_type);
            require_type(ctx, node->b->span, value(ctx, node->b), integer_type);
            node->symbol = bind(&inner, node->name, integer_type, false);
        }
        block_type(&inner, node->c, true, false);
        break;
    }
    case N_BREAK: case N_CONTINUE:
        if (!ctx->loops) error(p, node->span, "%s outside a loop", node->kind == N_BREAK ? "break" : "continue");
        node->stops = true;
        break;
    case N_RETURN:
        require_type(ctx, node->span, node->a ? value(ctx, node->a) : primitive(p, T_VOID), ctx->function->result);
        node->stops = true;
        break;
    default:
        h_fail("internal error: expected statement");
    }
}

static void order_type(Program *p, Type *type, unsigned depth) {
    if (type->kind < T_ARRAY || type->order > 0) return;
    if (type->order < 0) error(p, type->name, "recursive value type");
    if (depth > 256) error(p, type->name, "aggregate nesting exceeds 256 levels");
    type->order = -1;
    if (type->kind == T_ARRAY) order_type(p, type->element, depth + 1);
    else for (Field *field = type->fields; field; field = field->next) order_type(p, field->type, depth + 1);
    type->order = ++p->order;
}

void check(Program *p) {
    p->entry = find_function(p, (Span){"main", 4, 0, 0});
    if (!p->entry) error(p, whole(p), "missing main function");
    if (p->entry->params || (p->entry->result->kind != T_INT && p->entry->result->kind != T_VOID))
        error(p, p->entry->name, "main must take no parameters and return int or void");

    for (Type *type = p->types; type; type = type->next)
        if (!type->declared) error(p, type->name, "undefined type '%.*s'", (int)type->name.len, type->name.data);
    for (Function *function = p->functions; function; function = function->next) {
        if (!function->body) continue;
        Check ctx = {.program = p, .function = function};
        for (Field *field = function->params; field; field = field->next)
            bind(&ctx, field->name, field->type, false);
        function->symbols = ctx.scope;
        Type *result = block_type(&ctx, function->body, true, function->result->kind != T_VOID);
        if (!function->body->stops && function->result->kind != T_VOID) {
            if (!function->body->b) error(p, function->name, "missing return value");
            require_type(&ctx, function->body->b->span, result, function->result);
        }
    }
    for (Type *type = p->types; type; type = type->next) order_type(p, type, 0);
}
