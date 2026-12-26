#include "helio_host.h"
#include "helio.h"

static bool generic_function_accepts(Type *actual, Type *parameter, Function *target) {
    if (generic_value_type(actual, 0)) return true;
    return (actual->kind == T_OWNED || actual->kind == T_VIEW) &&
           !type_uses_generic(target->result, parameter);
}

static void prepare_generic_call(Program *p, Node *call, Function *target) {
    unsigned arity = 0;
    for (Type *param = target->generic_params; param; param = param->next) arity++;
    if ((unsigned)call->op > arity)
        error(p, call->span, "wrong number of function type arguments: expected at most %u, got %d",
              arity, call->op);
    for (Type *param = target->generic_params; param && param->id < (unsigned)call->op; param = param->next)
        if (!generic_function_accepts(call->generic_arguments[param->id], param, target))
            error(p, call->span, "generic type argument cannot escape its arena");
}

static void complete_generic_call(Program *p, Node *call, Function *target) {
    for (Type *param = target->generic_params; param; param = param->next) {
        Type **slot = &call->generic_arguments[param->id];
        if (!*slot) *slot = param->default_type;
        if (!*slot)
            error(p, call->span, "cannot infer type argument '%.*s'", (int)param->name.len, param->name.data);
        if (!generic_function_accepts(*slot, param, target))
            error(p, call->span, "generic type argument cannot escape its arena");
    }
}

typedef struct {
    Program *program;
    Symbol *scope;
#ifndef HELIO_HOSTED
    Function *function;
    Symbol *boundary;
    unsigned loops;
    int64_t scope_depth, loop_depth;
#endif
    unsigned expression_depth;
} Check;

static void automatic_collection(Node *node) {
    node->collection_form = COLLECTION_AUTOMATIC;
    node->origin_depth = 1; // Private storage has no lexical capability.
}

// Mutable bindings carry a conservative depth until all definitions are known.
static bool defer_escape(Node *node, int64_t depth) {
    if (depth < 1 || node->arena || !node->type || !type_is_scoped(node->type)) return false;
    node->deferred_escape = true;
    return true;
}

// Resolve owner fields before checking any uses, including forward references.
static void resolve_owner_fields(Program *p) {
    for (Type *t = p->types; t; t = t->next) {
        for (Field *f = t->fields; f; f = f->next) {
            if (f->type->kind != T_OWNER) continue;
            if (t->owner_field) error(p, f->name, "struct can have only one arena owner");
            t->owner_field = f;
        }
    }
    for (Type *t = p->types; t; t = t->next) {
        if ((t->element && t->element->owner_field) || (t->failure && t->failure->owner_field))
            error(p, t->name.data ? t->name : t->element->name, "owner struct cannot be a container element");
        for (Field *f = t->fields; f; f = f->next) {
            if (f->type->owner_field) error(p, f->name, "owner structs cannot be nested");
            if (!f->lifetime_name.data) {
                if (type_is_scoped(f->type)) error(p, f->name, "field cannot be a scoped value");
                continue;
            }
            if (f->type->kind != T_OWNED && f->type->kind != T_VIEW &&
                !(t->generic_params && f->type->kind == T_GENERIC))
                error(p, f->name, "only owned and view fields may use an in clause");
            if (!t->owner_field || !same(f->lifetime_name, t->owner_field->name))
                error(p, f->lifetime_name, "field association must name an arena_owner field");
            f->lifetime = t->owner_field;
        }
    }
}

static void link_parents(Node *node, Node *parent) {
    for (; node; node = node->next) {
        node->parent = parent;
        link_parents(node->a, node);
        link_parents(node->b, node);
        link_parents(node->c, node);
    }
}

// The direct return consumes the owner and ends the borrow atomically.
static bool returning_owner(Node *name) {
    Node *init = name->parent;
    if (!init || init->kind != N_INIT) return false;
    Node *literal = init->parent;
    return literal && literal->kind == N_STRUCT && literal->annotation->owner_field &&
           same(init->span, literal->annotation->owner_field->name) &&
           literal->parent && literal->parent->kind == N_RETURN;
}

static void check_owner_literal(Program *p, Node *node, Type *type) {
    Node *owner = NULL;
    for (Node *item = node->a; item; item = item->next)
        if (same(item->span, type->owner_field->name)) owner = item->a;
    for (Node *item = node->a; item; item = item->next) {
        Field *field = find_field(type, item->span);
        Node *value = item->a;
        if (field->lifetime) {
            if (!owner || owner->kind != N_NAME || !value->arena ||
                value->arena->borrow_source != owner->symbol)
                error(p, value->span, "field does not belong to the supplied arena owner");
        } else if (value->origin_depth) {
            error(p, value->span, "scoped value would escape its arena");
        }
    }
}

static void check_owner_projection(Program *p, Node *field, Type *type) {
    if (field->a->kind != N_NAME)
        error(p, field->span, "bind the owner struct before accessing its fields");
    if (type->kind == T_OWNER)
        error(p, field->span, "cannot extract an arena owner from its struct");
    if (!type_is_scoped(type)) return;
    Node *use = field->parent;
    if (use && use->a == field) {
        if (type->element != p->buffer_type &&
            (use->kind == N_INDEX || (use->kind == N_FIELD && is(use->span, "len")))) return;
        if (use->kind == N_CALL && use->function && use->function->native &&
            (is(use->span, "array_capacity") || is(use->span, "buffer_len") ||
             is(use->span, "buffer_capacity") || is(use->span, "buffer_string"))) return;
    }
    error(p, field->span, "cannot extract an arena-backed field from its owner struct");
}

static void finish_value(Program *p, Node *node, Type *type) {
    if (type->kind == T_TUPLE && node->kind == N_CALL &&
        (!node->parent || !((node->parent->kind == N_DESTRUCT && node->parent->b == node) ||
                             (node->parent->kind == N_RETURN && node->parent->a == node))))
        error(p, node->span, "multiple return call requires destructuring or return");
    if (node->kind == N_CALL && node->function->fresh_result) {
        node->collection_form = COLLECTION_FRESH_CALL;
        node->origin_depth = 1;
    }
    node->type = type;
    if (node->kind == N_STRUCT && type->owner_field) check_owner_literal(p, node, type);
    if (node->kind == N_FIELD && node->a->type->owner_field)
        check_owner_projection(p, node, type);
    if (node->kind == N_ASSIGN) {
        Node *root = node->a;
        while (root->kind == N_INDEX || root->kind == N_FIELD) root = root->a;
        if (root->type->owner_field && root != node->a)
            error(p, node->span, "replace the whole owner struct instead of a field");
        // A mutable handle may have different origins on different paths.
        if (root == node->a && type_is_scoped(root->type) && root->symbol->arena != node->b->arena)
            root->symbol->arena = NULL;
    }
    // Index evaluation runs after the handle was read. It must not transfer
    // or replace the struct that keeps that storage alive.
    if (node->kind == N_NAME && type->owner_field &&
        (!node->parent || node->parent->kind != N_FIELD)) {
        for (Node *child = node; child->parent; child = child->parent) {
            Node *index = child->parent;
            if (index->kind == N_INDEX && index->b == child && index->a->kind == N_FIELD &&
                index->a->a->symbol == node->symbol)
                error(p, node->span, "cannot move an owner struct during indexing");
        }
    }
}


static void check_owner_access(Check *ctx, Node *node) {
    if (!node->symbol || node->symbol->type->kind != T_OWNER) return;
    for (Symbol *s = ctx->scope; s; s = s->next)
        if (s->borrow_source == node->symbol && !returning_owner(node))
            error(ctx->program, node->span, "arena owner is borrowed");
}

typedef struct {
    const char *name, *native;
    TypeKind result;
    unsigned argc;
    TypeKind args[7];
    bool internal;
} Builtin;

static void install_builtin(Program *p, const Builtin *builtin, bool math_private) {
    Function *function = allocate(sizeof(*function));
    *function = (Function){
        .name = {.data = builtin->name, .len = strlen(builtin->name)},
        .result = primitive(p, builtin->result), .native = builtin->native,
        .math_private = math_private, .next = p->functions
    };
    p->functions = function;
    Field **tail = &function->params;
    for (unsigned arg = 0; arg < builtin->argc; arg++) {
        *tail = allocate(sizeof(**tail));
        (*tail)->type = primitive(p, builtin->args[arg]);
        tail = &(*tail)->next;
    }
}

static void install_typed_builtin(Program *p, const char *name, const char *native,
                                  Type *result, unsigned argc, Type **args) {
    Function *function = allocate(sizeof(*function));
    *function = (Function){
        .name = {.data = name, .len = strlen(name)}, .result = result, .native = native,
        .next = p->functions
    };
    p->functions = function;
    Field **tail = &function->params;
    for (unsigned arg = 0; arg < argc; arg++) {
        *tail = allocate(sizeof(**tail));
        (*tail)->type = args[arg];
        tail = &(*tail)->next;
    }
}

void install_math_builtins(Program *p) {
    static const Builtin math[] = {
        {"sqrt", "sqrt", T_FLOAT, 1, {T_FLOAT}, false},
        {"floor", "floor", T_FLOAT, 1, {T_FLOAT}, false},
        {"ceil", "ceil", T_FLOAT, 1, {T_FLOAT}, false},
        {"round", "round", T_FLOAT, 1, {T_FLOAT}, false},
        {"sin", "sin", T_FLOAT, 1, {T_FLOAT}, false},
        {"cos", "cos", T_FLOAT, 1, {T_FLOAT}, false},
        {"pow", "pow", T_FLOAT, 2, {T_FLOAT, T_FLOAT}, false},
        {"fabs", "fabs", T_FLOAT, 1, {T_FLOAT}, false}
    };
    for (size_t i = 0; i < sizeof(math) / sizeof(math[0]); i++) {
        Span name = {.data = math[i].name, .len = strlen(math[i].name), .source = &p->math};
        require_new_function(p, name);
        install_builtin(p, &math[i], false);
    }
    const Builtin domain_error = {"negative_isqrt", "h_fail", T_VOID, 0, {0}, false};
    install_builtin(p, &domain_error, true);
}

void install_builtins(Program *p) {
    static const Builtin builtins[] = {
        {"int", "h_int_from_float", T_INT, 1, {T_FLOAT}, false},
        {"float", "h_float_from_int", T_FLOAT, 1, {T_INT}, false},
        {"print", "print", T_VOID, 1, {T_VOID}, false},
        {"println", "println", T_VOID, 1, {T_VOID}, false},
        {"eprint", "eprint", T_VOID, 1, {T_VOID}, false},
        {"eprintln", "eprintln", T_VOID, 1, {T_VOID}, false},
        {"read_file", "h_read_file", T_STRING, 1, {T_STRING}, false},
        {"write_file", "h_write_file", T_VOID, 2, {T_STRING, T_STRING}, false},
        {"file_open_read", "h_file_open_read", T_INT, 1, {T_STRING}, false},
        {"file_open_write", "h_file_open_write", T_INT, 1, {T_STRING}, false},
        {"file_open_append", "h_file_open_append", T_INT, 1, {T_STRING}, false},
        {"file_write", "h_file_write", T_VOID, 2, {T_INT, T_STRING}, false},
        {"file_close", "h_file_close", T_VOID, 1, {T_INT}, false},
        {"arg_count", "h_arg_count", T_INT, 0, {0}, false},
        {"arg_at", "h_arg_at", T_STRING, 1, {T_INT}, false},
        {"exit_code", "h_exit_code", T_VOID, 1, {T_INT}, false},
        {"array_push", "h_array_push", T_VOID, 0, {0}, false},
        {"array_pop", "h_array_pop", T_VOID, 0, {0}, false},
        {"array_capacity", "h_array_capacity", T_VOID, 0, {0}, false},
        {"alloc", "h_arena_fill", T_VOID, 0, {0}, false},
        {"slice", "h_view_slice", T_VOID, 0, {0}, false},
        {"relocate", "h_arena_relocate", T_VOID, 0, {0}, false},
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
        {"compiler_branch_statement", "h_compiler_branch_statement", T_VOID, 1, {T_INT}, true},
        {"compiler_named_type", "h_compiler_named_type", T_INT, 2, {T_INT, T_INT}, true},
        {"compiler_generic_type", "h_compiler_generic_type", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_generic_default", "h_compiler_generic_default", T_VOID, 1, {T_INT}, true},
        {"compiler_call_type_arg", "h_compiler_call_type_arg", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_parse_generic_struct", "h_compiler_parse_generic_struct", T_BOOL, 2, {T_INT, T_INT}, true},
        {"compiler_type_generic_arity", "h_compiler_type_generic_arity", T_INT, 1, {T_INT}, true},
        {"compiler_type_generic_params", "h_compiler_type_generic_params", T_VOID, 1, {T_INT}, true},
        {"compiler_generic_begin", "h_compiler_generic_begin", T_INT, 3, {T_INT, T_INT, T_INT}, true},
        {"compiler_generic_arg", "h_compiler_generic_arg", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_generic_end", "h_compiler_generic_end", T_INT, 1, {T_INT}, true},
        {"compiler_array_type", "h_compiler_array_type", T_INT, 4, {T_INT, T_INT, T_INT, T_INT}, true},
        {"compiler_parse_is_scoped", "h_compiler_parse_is_scoped", T_BOOL, 1, {T_INT}, true},
        {"compiler_parse_is_generic", "h_compiler_parse_is_generic", T_BOOL, 1, {T_INT}, true},
        {"compiler_parse_has_generic", "h_compiler_parse_has_generic", T_BOOL, 1, {T_INT}, true},
        {"compiler_parse_is_open_array", "h_compiler_parse_is_open_array", T_BOOL, 1, {T_INT}, true},
        {"compiler_parse_tagged_type", "h_compiler_parse_tagged_type", T_INT, 4, {T_INT, T_INT, T_INT, T_INT}, true},
        {"compiler_parse_buffer_type", "h_compiler_parse_buffer_type", T_INT, 2, {T_BOOL, T_INT}, true},
        {"compiler_module_type", "h_compiler_module_type", T_INT, 4, {T_INT, T_INT, T_INT, T_INT}, true},
        {"compiler_type_is_void", "h_compiler_type_is_void", T_BOOL, 1, {T_INT}, true},
        {"compiler_type_declared", "h_compiler_type_declared", T_BOOL, 1, {T_INT}, true},
        {"compiler_declare_type", "h_compiler_declare_type", T_VOID, 3, {T_INT, T_INT, T_INT}, true},
        {"compiler_type_public", "h_compiler_type_public", T_VOID, 2, {T_INT, T_BOOL}, true},
        {"compiler_type_fields", "h_compiler_type_fields", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_has_field", "h_compiler_has_field", T_BOOL, 3, {T_INT, T_INT, T_INT}, true},
        {"compiler_field", "h_compiler_field", T_INT, 3, {T_INT, T_INT, T_INT}, true},
        {"compiler_field_link", "h_compiler_field_link", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_field_default", "h_compiler_field_default", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_field_lifetime", "h_compiler_field_lifetime", T_VOID, 3, {T_INT, T_INT, T_INT}, true},
        {"compiler_require_new_function", "h_compiler_require_new_function", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_import_path", "h_compiler_import_path", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_import", "h_compiler_import", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_function", "h_compiler_function", T_VOID, 7, {T_INT, T_INT, T_INT, T_INT, T_INT, T_INT, T_BOOL}, true},
        {"compiler_return_shape", "h_compiler_return_shape", T_INT, 2, {T_INT, T_INT}, true},
        {"compiler_return_part", "h_compiler_return_part", T_VOID, 4, {T_INT, T_INT, T_INT, T_INT}, true},
        {"compiler_check_kind", "h_compiler_check_kind", T_STRING, 1, {T_INT}, true},
        {"compiler_check_child", "h_compiler_check_child", T_INT, 2, {T_INT, T_INT}, true},
        {"compiler_check_text", "h_compiler_check_text", T_STRING, 1, {T_INT}, true},
        {"compiler_check_op", "h_compiler_check_op", T_STRING, 1, {T_INT}, true},
        {"compiler_check_error", "h_compiler_check_error", T_VOID, 2, {T_INT, T_STRING}, true},
        {"compiler_check_depth", "h_compiler_check_depth", T_INT, 1, {T_BOOL}, true},
        {"compiler_check_primitive", "h_compiler_check_primitive", T_INT, 1, {T_INT}, true},
        {"compiler_check_type", "h_compiler_check_type", T_INT, 2, {T_INT, T_BOOL}, true},
        {"compiler_check_set_type", "h_compiler_check_set_type", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_check_type_kind", "h_compiler_check_type_kind", T_INT, 1, {T_INT}, true},
        {"compiler_check_type_name", "h_compiler_check_type_name", T_STRING, 1, {T_INT}, true},
        {"compiler_check_element", "h_compiler_check_element", T_INT, 1, {T_INT}, true},
        {"compiler_check_failure", "h_compiler_check_failure", T_INT, 1, {T_INT}, true},
        {"compiler_check_is_scoped", "h_compiler_check_is_scoped", T_BOOL, 1, {T_INT}, true},
        {"compiler_check_is_move_only", "h_compiler_check_is_move_only", T_BOOL, 1, {T_INT}, true},
        {"compiler_check_array", "h_compiler_check_array", T_INT, 3, {T_INT, T_INT, T_INT}, true},
        {"compiler_check_math_constant", "h_compiler_check_math_constant", T_BOOL, 1, {T_INT}, true},
        {"compiler_check_binding", "h_compiler_check_binding", T_INT, 1, {T_INT}, true},
        {"compiler_check_set_provenance", "h_compiler_check_set_provenance", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_check_bind_provenance", "h_compiler_check_bind_provenance", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_check_automatic_collection", "h_compiler_check_automatic_collection", T_VOID, 1, {T_INT}, true},
        {"compiler_check_memory_provenance", "h_compiler_check_memory_provenance", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_check_temporary_text", "h_compiler_check_temporary_text", T_INT, 1, {T_INT}, true},
        {"compiler_check_relocate", "h_compiler_check_relocate", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_check_require_parameter_arena", "h_compiler_check_require_parameter_arena", T_VOID, 3, {T_INT, T_INT, T_INT}, true},
        {"compiler_check_call_provenance", "h_compiler_check_call_provenance", T_VOID, 1, {T_INT}, true},
        {"compiler_check_return_arena", "h_compiler_check_return_arena", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_check_parameter_provenance", "h_compiler_check_parameter_provenance", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_check_mutable", "h_compiler_check_mutable", T_BOOL, 1, {T_INT}, true},
        {"compiler_check_target", "h_compiler_check_target", T_INT, 1, {T_INT}, true},
        {"compiler_check_open_array_accepts", "h_compiler_check_open_array_accepts", T_BOOL, 2, {T_INT, T_INT}, true},
        {"compiler_check_generic_accepts", "h_compiler_check_generic_accepts", T_BOOL, 3, {T_INT, T_INT, T_INT}, true},
        {"compiler_check_specialize_call", "h_compiler_check_specialize_call", T_INT, 1, {T_INT}, true},
        {"compiler_check_params", "h_compiler_check_params", T_INT, 1, {T_INT}, true},
        {"compiler_check_result", "h_compiler_check_result", T_INT, 1, {T_INT}, true},
        {"compiler_check_result_lifetime", "h_compiler_check_result_lifetime", T_INT, 1, {T_INT}, true},
        {"compiler_check_native", "h_compiler_check_native", T_BOOL, 1, {T_INT}, true},
        {"compiler_check_fields", "h_compiler_check_fields", T_INT, 1, {T_INT}, true},
        {"compiler_check_field_next", "h_compiler_check_field_next", T_INT, 1, {T_INT}, true},
        {"compiler_check_field_type", "h_compiler_check_field_type", T_INT, 1, {T_INT}, true},
        {"compiler_check_field_name", "h_compiler_check_field_name", T_STRING, 1, {T_INT}, true},
        {"compiler_check_field_lifetime", "h_compiler_check_field_lifetime", T_INT, 1, {T_INT}, true},
        {"compiler_check_default", "h_compiler_check_default", T_INT, 1, {T_INT}, true},
        {"compiler_check_argument", "h_compiler_check_argument", T_INT, 2, {T_INT, T_INT}, true},
        {"compiler_check_bind_argument", "h_compiler_check_bind_argument", T_VOID, 3, {T_INT, T_INT, T_INT}, true},
        {"compiler_check_scope", "h_compiler_check_scope", T_INT, 0, {0}, true},
        {"compiler_check_restore_scope", "h_compiler_check_restore_scope", T_VOID, 1, {T_INT}, true},
        {"compiler_check_bind_span", "h_compiler_check_bind_span", T_INT, 1, {T_INT}, true},
        {"compiler_check_param_span", "h_compiler_check_param_span", T_INT, 1, {T_INT}, true},
        {"compiler_check_function_span", "h_compiler_check_function_span", T_INT, 1, {T_INT}, true},
        {"compiler_check_span_error", "h_compiler_check_span_error", T_VOID, 2, {T_INT, T_STRING}, true},
        {"compiler_check_duplicate", "h_compiler_check_duplicate", T_BOOL, 2, {T_INT, T_INT}, true},
        {"compiler_check_declare", "h_compiler_check_declare", T_VOID, 4, {T_INT, T_INT, T_BOOL, T_INT}, true},
        {"compiler_check_is_var", "h_compiler_check_is_var", T_BOOL, 1, {T_INT}, true},
        {"compiler_check_discard_branch", "h_compiler_check_discard_branch", T_VOID, 1, {T_INT}, true},
        {"compiler_check_body", "h_compiler_check_body", T_INT, 1, {T_INT}, true},
        {"compiler_check_save_params", "h_compiler_check_save_params", T_VOID, 1, {T_INT}, true},
        {"compiler_check_stops", "h_compiler_check_stops", T_BOOL, 1, {T_INT}, true},
        {"compiler_check_set_stops", "h_compiler_check_set_stops", T_VOID, 2, {T_INT, T_BOOL}, true},
        {"compiler_check_scoped_type", "h_compiler_check_scoped_type", T_INT, 2, {T_INT, T_INT}, true},
        {"compiler_check_origin", "h_compiler_check_origin", T_INT, 1, {T_INT}, true},
        {"compiler_check_defer_escape", "h_compiler_check_defer_escape", T_BOOL, 2, {T_INT, T_INT}, true},
        {"compiler_check_set_origin", "h_compiler_check_set_origin", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_check_binding_depth", "h_compiler_check_binding_depth", T_INT, 2, {T_INT, T_BOOL}, true},
        {"compiler_check_lifetime", "h_compiler_check_lifetime", T_VOID, 2, {T_INT, T_INT}, true},
        {"compiler_check_moved", "h_compiler_check_moved", T_BOOL, 1, {T_INT}, true},
        {"compiler_check_mark_moved", "h_compiler_check_mark_moved", T_VOID, 1, {T_INT}, true},
        {"compiler_check_move_snapshot", "h_compiler_check_move_snapshot", T_STRING, 0, {0}, true},
        {"compiler_check_restore_moves", "h_compiler_check_restore_moves", T_VOID, 2, {T_STRING, T_BOOL}, true},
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
        install_builtin(p, builtin, false);
    }
    Type *integer = primitive(p, T_INT);
    Type *string = primitive(p, T_STRING);
    Type *arena = &p->arena_type;
    install_typed_builtin(p, "arena_new", "h_arena_init", &p->owner_type, 0, NULL);
    install_typed_builtin(p, "arena_destroy", "h_arena_destroy", primitive(p, T_VOID), 1, (Type *[]){&p->owner_type});
    Type *owned_buffer = scoped_type(p, T_OWNED, p->buffer_type);
    Type *floating = primitive(p, T_FLOAT);
    Type *option_int = tagged_type(p, integer, NULL, (Span){.data = "text_byte", .len = 9});
    Type *option_string = tagged_type(p, string, NULL, (Span){.data = "text_slice", .len = 10});
    Type *option_float = tagged_type(p, floating, NULL, (Span){.data = "parse_float", .len = 11});
    Type *byte_args[] = {string, integer};
    Type *slice_args[] = {string, integer, integer};
    Type *parse_args[] = {string};
    install_typed_builtin(p, "text_byte", "h_text_byte_checked", option_int, 2, byte_args);
    install_typed_builtin(p, "text_slice", "h_text_slice_checked", option_string, 3, slice_args);
    install_typed_builtin(p, "parse_int", "h_parse_int", option_int, 1, parse_args);
    install_typed_builtin(p, "parse_float", "h_parse_float", option_float, 1, parse_args);
    install_typed_builtin(p, "read_line", "h_read_line", option_string, 0, NULL);
    Type *file_args[] = {integer};
    install_typed_builtin(p, "file_read_line", "h_file_read_line", option_string, 1, file_args);
    Type *buffer_new_args[] = {arena};
    Type *buffer_capacity_args[] = {arena, integer};
    Type *buffer_args[] = {owned_buffer};
    Type *buffer_push_args[] = {owned_buffer, integer};
    Type *buffer_append_args[] = {owned_buffer, string};
    install_typed_builtin(p, "buffer_new", "h_buffer_new", owned_buffer, 1, buffer_new_args);
    p->functions->result_lifetime = p->functions->params;
    install_typed_builtin(p, "buffer_with_capacity", "h_buffer_with_capacity", owned_buffer, 2, buffer_capacity_args);
    p->functions->result_lifetime = p->functions->params;
    install_typed_builtin(p, "buffer_len", "h_buffer_len", integer, 1, buffer_args);
    install_typed_builtin(p, "buffer_capacity", "h_buffer_capacity", integer, 1, buffer_args);
    install_typed_builtin(p, "buffer_clear", "h_buffer_clear", primitive(p, T_VOID), 1, buffer_args);
    install_typed_builtin(p, "buffer_pop", "h_buffer_pop", integer, 1, buffer_args);
    install_typed_builtin(p, "buffer_push", "h_buffer_push_byte", primitive(p, T_VOID), 2, buffer_push_args);
    install_typed_builtin(p, "buffer_append", "h_buffer_append_text", primitive(p, T_VOID), 2, buffer_append_args);
    install_typed_builtin(p, "buffer_string", "h_buffer_string", string, 1, buffer_args);
}

// The source argument list stays intact for evaluation. This table maps
// signature slots to explicit expressions or already checked defaults.
static Node *bound_argument(Node *call, Field *parameter) {
    return call->arguments ? call->arguments[parameter->param_index] : NULL;
}

static void bind_argument(Node *call, Field *parameter, Node *argument) {
    if (!call->arguments)
        call->arguments = allocate(call->function->param_count * sizeof(*call->arguments));
    if (argument) {
        argument->parameter = parameter;
        call->arguments[parameter->param_index] = argument->kind == N_NAMED_ARG ? argument->a : argument;
    } else {
        call->arguments[parameter->param_index] = parameter->default_value;
    }
}

static const char *type_name(Type *type) {
    if (type->kind == T_TUPLE) {
        Buffer name = {0};
        append(&name, "(");
        for (Field *part = type->fields; part; part = part->next)
            append(&name, "%s%s", part == type->fields ? "" : ", ", type_name(part->type));
        append(&name, ")");
        return name.data;
    }
    if (type->kind == T_GENERIC) return format("%.*s", (int)type->name.len, type->name.data);
    if (type->template) {
        Buffer name = {0};
        append(&name, "%.*s[", (int)type->name.len, type->name.data);
        for (unsigned i = 0; i < type->type_arg_count; i++)
            append(&name, "%s%s", i ? ", " : "", type_name(type->type_args[i]));
        append(&name, "]");
        return name.data;
    }
    if (type->kind == T_ARRAY)
        return format("[%s; %" PRId64 "]", type_name(type->element), type->length);
    if (type->kind == T_OWNED || type->kind == T_VIEW)
        return format("%s[%s]", type->kind == T_OWNED ? "owned" : "view", type_name(type->element));
    if (type->kind == T_OPTION) return format("option[%s]", type_name(type->element));
    if (type->kind == T_RESULT) return format("result[%s, %s]", type_name(type->element), type_name(type->failure));
    return format("%.*s", (int)type->name.len, type->name.data);
}

static void reject_bare_generic_struct(Program *p, Type *type, Span site, unsigned depth) {
    if (!type || depth > 64) return;
    if (type->kind == T_STRUCT && type->module &&
        module_for_source(p, site.source) != type->module &&
        !(type->template ? type->template->public : type->public))
        error(p, site, "private member '%.*s'", (int)type->name.len, type->name.data);
    if (type->kind == T_STRUCT && type->generic_params && !type->template)
        error(p, site, "generic struct requires type arguments");
    if (type->kind == T_ARRAY || type->kind == T_OPTION || type->kind == T_RESULT) {
        reject_bare_generic_struct(p, type->element, site, depth + 1);
        reject_bare_generic_struct(p, type->failure, site, depth + 1);
    }
    if (type->template)
        for (unsigned i = 0; i < type->type_arg_count; i++)
            reject_bare_generic_struct(p, type->type_args[i], site, depth + 1);
}

static void reject_bare_generic_annotations(Program *p, Node *node) {
    if (!node) return;
    reject_bare_generic_struct(p, node->annotation, node->span, 0);
    reject_bare_generic_annotations(p, node->a);
    reject_bare_generic_annotations(p, node->b);
    reject_bare_generic_annotations(p, node->c);
    reject_bare_generic_annotations(p, node->next);
}

// Move snapshots only contain the visible move-only bindings, innermost first.
static HString move_snapshot(Symbol *scope) {
    size_t count = 0;
    for (Symbol *symbol = scope; symbol; symbol = symbol->next)
        if (type_is_move_only(symbol->type)) count++;
    if (!count) return h_string("", 0);
    char *bits = h_allocate(count);
    size_t i = 0;
    for (Symbol *symbol = scope; symbol; symbol = symbol->next)
        if (type_is_move_only(symbol->type)) bits[i++] = symbol->moved;
    return h_string(bits, count);
}

static void restore_moves(Symbol *scope, HString bits, bool merge) {
    if (!bits.len) return;
    size_t i = 0;
    for (Symbol *symbol = scope; symbol; symbol = symbol->next)
        if (type_is_move_only(symbol->type))
            symbol->moved = bits.data[i++] || (merge && symbol->moved);
}

#ifndef HELIO_HOSTED
static const char *seed_rule(const char *operation, int lhs, int rhs, bool flag) {
    if (strcmp(operation, "type") == 0) return flag ? "" : "type mismatch";
    if (strcmp(operation, "assign") == 0) return flag ? "" : "cannot assign through a val binding";
    if (strcmp(operation, "duplicate") == 0) return flag ? "duplicate binding" : "";
    if (strcmp(operation, "print") == 0)
        return lhs >= T_INT && lhs <= T_STRING ? "" : "print expects a primitive value";
    if (strcmp(operation, "unary !") == 0) return lhs == T_BOOL ? "" : "expected bool operand";
    if (strcmp(operation, "unary +") == 0 || strcmp(operation, "unary -") == 0)
        return lhs == T_INT || lhs == T_FLOAT ? "" : "expected numeric operand";
    if (strcmp(operation, "unary ~") == 0)
        return lhs == T_INT ? "" : "bitwise complement requires an int operand";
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
    if (strcmp(operation, "&") == 0 || strcmp(operation, "|") == 0 ||
        strcmp(operation, "^") == 0 || strcmp(operation, "<<") == 0 || strcmp(operation, ">>") == 0)
        return lhs == T_INT ? "" : "bitwise operators require int operands";
    return numeric ? "" : "arithmetic requires numeric operands";
}

static const char *rule(const char *operation, Type *lhs, Type *rhs, bool flag) {
    int left = lhs ? lhs->kind : T_VOID;
    int right = rhs ? rhs->kind : T_VOID;
    return seed_rule(operation, left, right, flag);
}

static void require_type(Check *ctx, Span span, Type *actual, Type *expected) {
    if (expected->kind == T_ARRAY && expected->length == 0 && actual->kind == T_ARRAY &&
        actual->length > 0 && actual->element == expected->element) return;
    const char *reason = rule("type", actual, expected, actual == expected);
    if (*reason) error(ctx->program, span, "%s: expected %s, got %s",
                       reason, type_name(expected), type_name(actual));
}

static Symbol *lookup(Symbol *first, Symbol *end, Span name) {
    for (Symbol *symbol = first; symbol != end; symbol = symbol->next)
        if (same(symbol->name, name)) return symbol;
    return NULL;
}

static Symbol *bind(Check *ctx, Span name, Type *type, bool mutable) {
    bool duplicate = lookup(ctx->scope, ctx->boundary, name) != NULL;
    const char *reason = rule("duplicate", type, NULL, duplicate);
    if (*reason) error(ctx->program, name, "%s", reason);
    if (type->kind == T_VOID) error(ctx->program, name, "binding cannot have type void");
    Symbol *symbol = allocate(sizeof(*symbol));
    *symbol = (Symbol){.name = name, .type = type, .mutable = mutable,
                       .id = ++ctx->program->symbol_id, .next = ctx->scope,
                       .scope_depth = ctx->scope_depth};
    if (type->kind == T_ARENA) symbol->arena = symbol;
    ctx->scope = symbol;
    return symbol;
}

static Type *value(Check *ctx, Node *node);
static void statement(Check *ctx, Node *node);

static void move_value(Check *ctx, Node *node, Type *type) {
    if (!type_is_move_only(type) || node->kind != N_NAME) return;
    if (node->symbol->scope_depth < ctx->loop_depth)
        error(ctx->program, node->span, "cannot move an outer owned handle in a repeating loop");
    node->symbol->moved = true;
}

static void check_escape(Check *ctx, Node *node, int64_t depth) {
    if (node->origin_depth > depth && !defer_escape(node, depth))
        error(ctx->program, node->span, "scoped value would escape its arena");
}

static void temporary_text(Check *ctx, Node *node) {
    for (Symbol *symbol = ctx->scope; symbol; symbol = symbol->next) {
        if (symbol->type->kind == T_ARENA) {
            node->arena = symbol->arena;
            node->origin_depth = symbol->origin_depth;
            return;
        }
    }
}

static Type *block_type(Check *ctx, Node *block, bool function_body, bool wants_value) {
    Check inner = *ctx;
    if (!function_body) {
        inner.boundary = inner.scope;
        inner.scope_depth++;
    }
    for (Node *item = block->a; item; item = item->next) {
        statement(&inner, item);
        if (item->stops) block->stops = true;
    }
    Type *type = primitive(ctx->program, T_VOID);
    if (block->b) {
        if (wants_value) {
            type = value(&inner, block->b);
            if (type->kind == T_ARENA)
                error(ctx->program, block->b->span, "arena name can only be used by alloc");
            if (!(function_body && (ctx->function->result_lifetime || ctx->function->fresh_result)))
                check_escape(&inner, block->b, inner.scope_depth - 1);
            move_value(&inner, block->b, type);
            block->origin_depth = block->b->origin_depth;
        } else if (block->b->kind == N_IF_EXPR || block->b->kind == N_MATCH_EXPR) {
            block->b->kind = block->b->kind == N_MATCH_EXPR ? N_MATCH_STMT : N_IF_STMT;
            statement(&inner, block->b);
        } else {
            value(&inner, block->b);
        }
        if (block->b->stops) block->stops = true;
    }
    return block->type = type;
}

#else
// The hosted checker accesses C records through typed handles.
static Check *active_check;

void h_f_check_function(int64_t function);
int64_t h_f_native_text_use(HString native);
void h_f_check_defaults(int64_t function);
void h_f_check_entry(int64_t function);
int64_t h_f_scope_index(HString names, HString wanted);

static Symbol *lookup(Symbol *first, Symbol *end, Span name) {
    if (first == end) return NULL;
    Buffer snapshot = {0};
    for (Symbol *symbol = first; symbol != end; symbol = symbol->next)
        append(&snapshot, "%.*s\n", (int)symbol->name.len, symbol->name.data);
    int64_t index = h_f_scope_index(h_string(snapshot.data, snapshot.len), h_string(name.data, name.len));
    if (index < 0) return NULL;
    for (Symbol *symbol = first; symbol != end; symbol = symbol->next)
        if (index-- == 0) return symbol;
    h_fail("internal error: invalid scope index");
    return NULL;
}

static Check *current_check(void) {
    if (!active_check) h_fail("internal error: no active checker scope");
    return active_check;
}

static HBuffer *check_handles(void) { return &current_check()->program->check_handles; }

static int64_t node_id(Node *node) {
    if (!node) return 0;
    if (!node->check_handle) node->check_handle = host_handle(check_handles(), node, HANDLE_NODE);
    return node->check_handle;
}

static int64_t type_id(Type *type) {
    if (!type) return 0;
    if (!type->check_handle) type->check_handle = host_handle(check_handles(), type, HANDLE_TYPE);
    return type->check_handle;
}

static int64_t field_id(Field *field) {
    if (!field) return 0;
    if (!field->check_handle) field->check_handle = host_handle(check_handles(), field, HANDLE_FIELD);
    return field->check_handle;
}

static void *check_record(int64_t handle, HandleKind kind) {
    if (!handle) h_fail("internal error: missing checker record");
    return host_record(check_handles(), handle, kind);
}

static bool open_array(Type *type) { return type && type->kind == T_ARRAY && type->length == 0; }


static bool generic_accepts(Program *p, Node *call, Type *actual, Type *expected) {
    if (expected->kind == T_GENERIC) {
        if (!generic_function_accepts(actual, expected, call->function))
            error(p, call->span, "generic type argument cannot escape its arena");
        Type **slot = &call->generic_arguments[expected->id];
        if (!*slot) *slot = actual;
        return *slot == actual;
    }
    if (!type_has_generic(expected)) return false;
    if (actual->kind != expected->kind ||
        (expected->kind == T_ARRAY && expected->length != 0 && actual->length != expected->length)) return false;
    if (expected->kind == T_ARRAY || expected->kind == T_OPTION || expected->kind == T_RESULT) {
        bool element = type_has_generic(expected->element) ?
            generic_accepts(p, call, actual->element, expected->element) :
            actual->element == expected->element;
        if (!element) return false;
        if (expected->failure)
            return type_has_generic(expected->failure) ?
                generic_accepts(p, call, actual->failure, expected->failure) :
                actual->failure == expected->failure;
        return true;
    }
    if (expected->template) {
        if (actual->template != expected->template) return false;
        for (unsigned i = 0; i < expected->type_arg_count; i++)
            if (type_has_generic(expected->type_args[i]) ?
                !generic_accepts(p, call, actual->type_args[i], expected->type_args[i]) :
                actual->type_args[i] != expected->type_args[i]) return false;
        return true;
    }
    return false;
}

static void replace_generic_annotations(Program *p, Node *node, Type **arguments) {
    if (!node) return;
    if (node->annotation && type_has_generic(node->annotation))
        node->annotation = specialize_type(p, node->annotation, arguments);
    for (unsigned i = 0; i < 8; i++)
        if (node->generic_arguments[i] && type_has_generic(node->generic_arguments[i]))
            node->generic_arguments[i] = specialize_type(p, node->generic_arguments[i], arguments);
    replace_generic_annotations(p, node->a, arguments);
    replace_generic_annotations(p, node->b, arguments);
    replace_generic_annotations(p, node->c, arguments);
    replace_generic_annotations(p, node->next, arguments);
}

bool h_compiler_check_generic_accepts(int64_t call_id, int64_t actual_id, int64_t expected_id) {
    Node *call = check_record(call_id, HANDLE_NODE);
    return generic_accepts(current_check()->program, call,
                           check_record(actual_id, HANDLE_TYPE), check_record(expected_id, HANDLE_TYPE));
}

static Node *copy_node(Node *node) {
    if (!node) return NULL;
    Node *copy = allocate(sizeof(*copy));
    *copy = *node;
    copy->a = copy_node(node->a); copy->b = copy_node(node->b);
    copy->c = copy_node(node->c); copy->next = copy_node(node->next);
    copy->type = NULL; copy->symbol = NULL; copy->function = NULL;
    copy->arguments = NULL; copy->parameter = NULL; copy->arena = NULL;
    copy->origin_depth = 0; copy->stops = false; copy->check_handle = 0;
    return copy;
}

static Field *copy_params(Field *field, Node *call) {
    Field *first = NULL, **tail = &first;
    for (; field; field = field->next) {
        Field *copy = allocate(sizeof(*copy));
        *copy = *field;
        copy->next = NULL; copy->check_handle = 0; copy->param_index = 0;
        if (open_array(field->type)) {
            Node *argument = call->arguments[field->param_index];
            Node *expression = argument && argument->kind == N_NAMED_ARG ? argument->a : argument;
            if (!expression || expression->type->kind != T_ARRAY || expression->type->length == 0 ||
                expression->type->element !=
                    specialize_type(current_check()->program, field->type->element,
                                    call->generic_arguments))
                error(current_check()->program, expression ? expression->span : call->span,
                      "type mismatch: expected %s, got %s", type_name(field->type),
                      expression ? type_name(expression->type) : "missing argument");
            copy->type = expression->type;
        } else if (type_has_generic(field->type)) {
            copy->type = specialize_type(current_check()->program, field->type,
                                         call->generic_arguments);
        }
        *tail = copy; tail = &copy->next;
    }
    return first;
}

static bool same_concrete_signature(Function *function, Function *base, Field *params, Node *call) {
    if (function->template != base) return false;
    for (Type *param = base->generic_params; param; param = param->next)
        if (function->generic_arguments[param->id] != call->generic_arguments[param->id]) return false;
    Field *left = function->params;
    for (Field *right = params; left && right; left = left->next, right = right->next)
        if (left->type != right->type) return false;
    return !left;
}

bool h_compiler_check_open_array_accepts(int64_t actual_id, int64_t expected_id) {
    Type *actual = check_record(actual_id, HANDLE_TYPE);
    Type *expected = check_record(expected_id, HANDLE_TYPE);
    return open_array(expected) && actual->kind == T_ARRAY && actual->length > 0 &&
           actual->element == expected->element;
}

int64_t h_compiler_check_specialize_call(int64_t call_id) {
    Node *call = check_record(call_id, HANDLE_NODE);
    Function *base = call->function;
    complete_generic_call(current_check()->program, call, base);
    bool needs = false;
    for (Field *field = base->params; field; field = field->next) if (open_array(field->type)) needs = true;
    if (base->generic_params) needs = true;
    if (!needs) return host_handle(check_handles(), base, HANDLE_FUNCTION);
    Field *params = copy_params(base->params, call);
    Program *p = current_check()->program;
    for (Function *candidate = p->functions; candidate; candidate = candidate->next) {
        if (same_concrete_signature(candidate, base, params, call)) {
            call->function = candidate;
            return host_handle(check_handles(), candidate, HANDLE_FUNCTION);
        }
    }
    unsigned count = 0;
    for (Function *candidate = p->functions; candidate; candidate = candidate->next)
        if (candidate->template == base) count++;
    if (count >= 128) error(p, call->span, "specialization limit exceeded (128 per function)");
    Function *special = allocate(sizeof(*special));
    *special = *base;
    for (Type *param = base->generic_params; param; param = param->next)
        special->generic_arguments[param->id] = call->generic_arguments[param->id];
    special->params = params; special->body = copy_node(base->body); special->symbols = NULL;
    special->generic_params = NULL;
    if (type_has_generic(base->result))
        special->result = specialize_type(p, base->result, call->generic_arguments);
    replace_generic_annotations(p, special->body, call->generic_arguments);
    special->template = base; special->specialization_id = count + 1; special->next = NULL;
    Function **tail = &p->functions;
    while (*tail) tail = &(*tail)->next;
    *tail = special;
    call->function = special;
    return host_handle(check_handles(), special, HANDLE_FUNCTION);
}

HString h_compiler_check_kind(int64_t handle) {
    Node *node = check_record(handle, HANDLE_NODE);
    const char *name = node_kind_name(node->kind);
    return h_string(name, strlen(name));
}

int64_t h_compiler_check_child(int64_t handle, int64_t index) {
    Node *node = check_record(handle, HANDLE_NODE);
    Node *children[] = {node->a, node->b, node->c, node->next};
    return node_id(children[h_index(index, 4, "internal error: invalid checker child index")]);
}

HString h_compiler_check_text(int64_t handle) {
    Node *node = check_record(handle, HANDLE_NODE);
    return h_string(node->span.data, node->span.len);
}

HString h_compiler_check_op(int64_t handle) {
    Node *node = check_record(handle, HANDLE_NODE);
    const char *op = spelling(node->op);
    return h_string(op, strlen(op));
}

void h_compiler_check_error(int64_t handle, HString message) {
    Node *node = check_record(handle, HANDLE_NODE);
    error(current_check()->program, node->span, "%.*s", (int)message.len, message.data);
}

int64_t h_compiler_check_depth(bool enter) {
    Check *ctx = current_check();
    return enter ? ++ctx->expression_depth : --ctx->expression_depth;
}

int64_t h_compiler_check_primitive(int64_t kind) {
    Program *p = current_check()->program;
    return type_id(primitive(p, (TypeKind)h_index(kind, 5, "internal error: invalid primitive kind")));
}

int64_t h_compiler_check_type(int64_t handle, bool annotation) {
    Node *node = check_record(handle, HANDLE_NODE);
    return type_id(annotation ? node->annotation : node->type);
}

void h_compiler_check_set_type(int64_t handle, int64_t type) {
    Node *node = check_record(handle, HANDLE_NODE);
    finish_value(current_check()->program, node, check_record(type, HANDLE_TYPE));
}

int64_t h_compiler_check_type_kind(int64_t handle) {
    Type *type = check_record(handle, HANDLE_TYPE);
    return type->kind;
}

HString h_compiler_check_type_name(int64_t handle) {
    const char *name = type_name(check_record(handle, HANDLE_TYPE));
    return h_string(name, strlen(name));
}

int64_t h_compiler_check_element(int64_t handle) {
    Type *type = check_record(handle, HANDLE_TYPE);
    return type_id(type->element);
}

int64_t h_compiler_check_failure(int64_t handle) {
    Type *type = check_record(handle, HANDLE_TYPE);
    return type_id(type->failure);
}

bool h_compiler_check_is_scoped(int64_t handle) {
    return type_is_scoped(check_record(handle, HANDLE_TYPE));
}

bool h_compiler_check_is_move_only(int64_t handle) {
    return type_is_move_only(check_record(handle, HANDLE_TYPE));
}

int64_t h_compiler_check_array(int64_t handle, int64_t element, int64_t length) {
    Node *node = check_record(handle, HANDLE_NODE);
    Type *type = array_type(current_check()->program, check_record(element, HANDLE_TYPE), length);
    if (!type->name.data) type->name = node->span;
    return type_id(type);
}

int64_t h_compiler_check_scoped_type(int64_t kind, int64_t element) {
    return type_id(scoped_type(current_check()->program, (TypeKind)kind,
                               host_record(check_handles(), element, HANDLE_TYPE)));
}

bool h_compiler_check_defer_escape(int64_t handle, int64_t depth) {
    return defer_escape(check_record(handle, HANDLE_NODE), depth);
}
int64_t h_compiler_check_origin(int64_t handle) {
    Node *node = check_record(handle, HANDLE_NODE);
    return node->origin_depth;
}

void h_compiler_check_set_origin(int64_t handle, int64_t depth) {
    Node *node = check_record(handle, HANDLE_NODE);
    node->origin_depth = depth;
}

int64_t h_compiler_check_binding_depth(int64_t handle, bool origin) {
    Node *node = check_record(handle, HANDLE_NODE);
    return origin ? node->symbol->origin_depth : node->symbol->scope_depth;
}

void h_compiler_check_lifetime(int64_t depth, int64_t origin) {
    Symbol *symbol = current_check()->scope;
    symbol->scope_depth = depth;
    symbol->origin_depth = origin;
}

bool h_compiler_check_moved(int64_t handle) {
    Node *node = check_record(handle, HANDLE_NODE);
    return node->symbol->moved;
}

void h_compiler_check_mark_moved(int64_t handle) {
    Node *node = check_record(handle, HANDLE_NODE);
    node->symbol->moved = true;
}

HString h_compiler_check_move_snapshot(void) {
    return move_snapshot(current_check()->scope);
}

void h_compiler_check_restore_moves(HString bits, bool merge) {
    restore_moves(current_check()->scope, bits, merge);
}

int64_t h_compiler_check_binding(int64_t handle) {
    Node *node = check_record(handle, HANDLE_NODE);
    node->symbol = lookup(current_check()->scope, NULL, node->span);
    check_owner_access(current_check(), node);
    if (node->symbol) node->arena = node->symbol->arena;
    return node->symbol ? type_id(node->symbol->type) : 0;
}

/* Compile-time identity, separate from scope depth for sibling arenas. */
void h_compiler_check_set_provenance(int64_t node_handle, int64_t source_handle) {
    Node *node = check_record(node_handle, HANDLE_NODE);
    Node *source = check_record(source_handle, HANDLE_NODE);
    node->arena = source->arena;
}
void h_compiler_check_bind_provenance(int64_t owner_handle, int64_t source_handle) {
    Node *owner = check_record(owner_handle, HANDLE_NODE);
    Node *source = check_record(source_handle, HANDLE_NODE);
    if (owner->symbol) owner->symbol->arena = source->arena;
}
void h_compiler_check_automatic_collection(int64_t handle) {
    automatic_collection(check_record(handle, HANDLE_NODE));
}
void h_compiler_check_memory_provenance(int64_t node_handle, int64_t arena_handle) {
    Node *node = check_record(node_handle, HANDLE_NODE);
    Node *arena = check_record(arena_handle, HANDLE_NODE);
    node->arena = arena->arena;
}
int64_t h_compiler_check_temporary_text(int64_t node_handle) {
    Node *node = check_record(node_handle, HANDLE_NODE);
    for (Symbol *symbol = current_check()->scope; symbol; symbol = symbol->next) {
        if (symbol->type->kind == T_ARENA) {
            node->arena = symbol->arena;
            return symbol->origin_depth;
        }
    }
    return 0;
}
void h_compiler_check_relocate(int64_t source_handle, int64_t destination_handle) {
    Node *source = check_record(source_handle, HANDLE_NODE);
    Node *destination = check_record(destination_handle, HANDLE_NODE);
    Symbol *from = source->symbol, *to = destination->symbol;
    if (from->borrow_source) error(current_check()->program, source->span, "cannot relocate a borrowed arena");
    if (from == to || from->scope_depth != to->scope_depth + 1)
        error(current_check()->program, source->span, "relocation destination must be the enclosing arena");
    for (Symbol *symbol = current_check()->scope; symbol; symbol = symbol->next) {
        if (symbol != from && symbol->arena == from) {
            symbol->arena = to;
            symbol->origin_depth = to->origin_depth;
        }
    }
    from->moved = true;
}
void h_compiler_check_require_parameter_arena(int64_t node_handle, int64_t parameter_handle,
                                              int64_t arena_argument_handle) {
    Node *node = check_record(node_handle, HANDLE_NODE);
    Field *parameter = check_record(parameter_handle, HANDLE_FIELD);
    Node *arena_argument = check_record(arena_argument_handle, HANDLE_NODE);
    if (parameter->lifetime && node->arena != arena_argument->arena)
        error(current_check()->program, node->span, "value is not associated with required arena '%.*s'",
              (int)parameter->lifetime->name.len, parameter->lifetime->name.data);
}
void h_compiler_check_call_provenance(int64_t call_handle) {
    Node *call = check_record(call_handle, HANDLE_NODE);
    if (!call->function->result_lifetime) return;
    Node *argument = bound_argument(call, call->function->result_lifetime);
    if (!argument) h_fail("internal error: missing arena argument");
    call->arena = argument->arena;
    call->origin_depth = argument->origin_depth;
}
void h_compiler_check_return_arena(int64_t expression_handle, int64_t function_handle) {
    Node *expression = check_record(expression_handle, HANDLE_NODE);
    Function *function = check_record(function_handle, HANDLE_FUNCTION);
    Symbol *wanted = function->result_lifetime ?
        lookup(function->symbols, NULL, function->result_lifetime->name) : NULL;
    if (!wanted || expression->arena != wanted->arena)
        error(current_check()->program, expression->span,
              "returned value is not valid for the declared arena '%.*s'",
              function->result_lifetime ? (int)function->result_lifetime->name.len : 0,
              function->result_lifetime ? function->result_lifetime->name.data : "");
}
void h_compiler_check_parameter_provenance(int64_t parameter_handle, int64_t arena_handle) {
    Field *parameter = check_record(parameter_handle, HANDLE_FIELD);
    Field *arena = check_record(arena_handle, HANDLE_FIELD);
    Symbol *value = lookup(current_check()->scope, NULL, parameter->name);
    Symbol *capability = lookup(current_check()->scope, NULL, arena->name);
    if (!value || !capability) h_fail("internal error: missing parameter provenance");
    value->arena = capability->arena;
}

bool h_compiler_check_math_constant(int64_t handle) {
    Node *node = check_record(handle, HANDLE_NODE);
    return math_constant(current_check()->program, node->span) != NULL;
}

bool h_compiler_check_mutable(int64_t handle) {
    Node *node = check_record(handle, HANDLE_NODE);
    return node->symbol && node->symbol->mutable;
}

int64_t h_compiler_check_target(int64_t handle) {
    Node *node = check_record(handle, HANDLE_NODE);
    Program *p = current_check()->program;
    if (node->name.data) {
        Module *module = find_module(p, node->name);
        for (Function *candidate = p->functions; candidate; candidate = candidate->next)
            if (candidate->module == module && same(candidate->name, node->span)) {
                if (!candidate->public)
                    error(p, node->span, "private member '%.*s'", (int)node->span.len, node->span.data);
                node->function = candidate;
                break;
            }
        if (!node->function) error(p, node->span, "unknown export '%.*s'", (int)node->span.len, node->span.data);
    } else node->function = find_function(p, node->span);
    if (node->function) prepare_generic_call(p, node, node->function);
    return host_handle(check_handles(), node->function, HANDLE_FUNCTION);
}

int64_t h_compiler_check_params(int64_t handle) {
    Function *function = check_record(handle, HANDLE_FUNCTION);
    return field_id(function->params);
}

int64_t h_compiler_check_result(int64_t handle) {
    Function *function = check_record(handle, HANDLE_FUNCTION);
    return type_id(function->result);
}

int64_t h_compiler_check_result_lifetime(int64_t handle) {
    Function *function = check_record(handle, HANDLE_FUNCTION);
    return field_id(function->result_lifetime);
}

bool h_compiler_check_native(int64_t handle) {
    Function *function = check_record(handle, HANDLE_FUNCTION);
    return function->native != NULL;
}

int64_t h_compiler_check_fields(int64_t handle) {
    Type *type = check_record(handle, HANDLE_TYPE);
    return field_id(type->fields);
}

int64_t h_compiler_check_field_next(int64_t handle) {
    Field *field = check_record(handle, HANDLE_FIELD);
    return field_id(field->next);
}

int64_t h_compiler_check_field_type(int64_t handle) {
    Field *field = check_record(handle, HANDLE_FIELD);
    return type_id(field->type);
}

HString h_compiler_check_field_name(int64_t handle) {
    Field *field = check_record(handle, HANDLE_FIELD);
    return h_string(field->name.data ? field->name.data : "", field->name.len);
}

int64_t h_compiler_check_field_lifetime(int64_t handle) {
    Field *field = check_record(handle, HANDLE_FIELD);
    return field_id(field->lifetime);
}

int64_t h_compiler_check_default(int64_t handle) {
    Field *field = check_record(handle, HANDLE_FIELD);
    return node_id(field->default_value);
}

int64_t h_compiler_check_argument(int64_t call, int64_t parameter) {
    return node_id(bound_argument(check_record(call, HANDLE_NODE), check_record(parameter, HANDLE_FIELD)));
}

void h_compiler_check_bind_argument(int64_t call, int64_t parameter, int64_t argument) {
    bind_argument(check_record(call, HANDLE_NODE), check_record(parameter, HANDLE_FIELD),
                  host_record(check_handles(), argument, HANDLE_NODE));
}

int64_t h_compiler_check_scope(void) {
    Symbol *scope = current_check()->scope;
    if (!scope) return 0;
    if (!scope->check_handle)
        scope->check_handle = host_handle(check_handles(), scope, HANDLE_SYMBOL);
    return scope->check_handle;
}

void h_compiler_check_restore_scope(int64_t scope) {
    current_check()->scope = host_record(check_handles(), scope, HANDLE_SYMBOL);
}

int64_t h_compiler_check_bind_span(int64_t handle) {
    Node *node = check_record(handle, HANDLE_NODE);
    if (node->kind == N_ARM && !node->name.data) return 0;
    Span *binding = node->kind == N_RANGE || node->kind == N_ARM ? &node->name : &node->span;
    return host_handle(check_handles(), binding, HANDLE_SPAN);
}

int64_t h_compiler_check_param_span(int64_t handle) {
    Field *parameter = check_record(handle, HANDLE_FIELD);
    return host_handle(check_handles(), &parameter->name, HANDLE_SPAN);
}

int64_t h_compiler_check_function_span(int64_t handle) {
    Function *function = check_record(handle, HANDLE_FUNCTION);
    return host_handle(check_handles(), &function->name, HANDLE_SPAN);
}

void h_compiler_check_span_error(int64_t handle, HString message) {
    Span *span = check_record(handle, HANDLE_SPAN);
    error(current_check()->program, *span, "%.*s", (int)message.len, message.data);
}

bool h_compiler_check_duplicate(int64_t handle, int64_t boundary) {
    Span *span = check_record(handle, HANDLE_SPAN);
    Symbol *end = host_record(check_handles(), boundary, HANDLE_SYMBOL);
    return lookup(current_check()->scope, end, *span) != NULL;
}

void h_compiler_check_declare(int64_t handle, int64_t type, bool mutable, int64_t owner) {
    Check *ctx = current_check();
    Span *name = check_record(handle, HANDLE_SPAN);
    Type *binding_type = check_record(type, HANDLE_TYPE);
    Symbol *symbol = allocate(sizeof(*symbol));
    *symbol = (Symbol){
        .name = *name, .type = binding_type, .mutable = mutable,
        .id = ++ctx->program->symbol_id, .next = ctx->scope
    };
    if (binding_type->kind == T_ARENA) symbol->arena = symbol;
    ctx->scope = symbol;
    if (owner) {
        Node *node = check_record(owner, HANDLE_NODE);
        if (node->kind == N_ARENA && node->b) symbol->borrow_source = node->b->symbol;
        node->symbol = symbol;
    }
}

bool h_compiler_check_is_var(int64_t handle) {
    Node *node = check_record(handle, HANDLE_NODE);
    return node->mutable;
}

void h_compiler_check_discard_branch(int64_t handle) {
    Node *node = check_record(handle, HANDLE_NODE);
    node->kind = node->kind == N_MATCH_EXPR ? N_MATCH_STMT : N_IF_STMT;
}

int64_t h_compiler_check_body(int64_t handle) {
    Function *function = check_record(handle, HANDLE_FUNCTION);
    return node_id(function->body);
}

void h_compiler_check_save_params(int64_t handle) {
    Function *function = check_record(handle, HANDLE_FUNCTION);
    function->symbols = current_check()->scope;
}

bool h_compiler_check_stops(int64_t handle) {
    Node *node = check_record(handle, HANDLE_NODE);
    return node->stops;
}

void h_compiler_check_set_stops(int64_t handle, bool stops) {
    Node *node = check_record(handle, HANDLE_NODE);
    node->stops = stops;
}

#endif

#ifndef HELIO_HOSTED
static bool seed_open_array(Type *type) { return type && type->kind == T_ARRAY && type->length == 0; }

static bool seed_generic_accepts(Check *ctx, Node *call, Type *actual, Type *expected) {
    if (expected->kind == T_GENERIC) {
        if (!generic_function_accepts(actual, expected, call->function))
            error(ctx->program, call->span, "generic type argument cannot escape its arena");
        Type **slot = &call->generic_arguments[expected->id];
        if (!*slot) *slot = actual;
        return *slot == actual;
    }
    if (!type_has_generic(expected)) return false;
    if (actual->kind != expected->kind ||
        (expected->kind == T_ARRAY && expected->length != 0 && actual->length != expected->length)) return false;
    if (expected->kind == T_ARRAY || expected->kind == T_OPTION || expected->kind == T_RESULT) {
        bool element = type_has_generic(expected->element) ?
            seed_generic_accepts(ctx, call, actual->element, expected->element) :
            actual->element == expected->element;
        if (!element) return false;
        if (expected->failure)
            return type_has_generic(expected->failure) ?
                seed_generic_accepts(ctx, call, actual->failure, expected->failure) :
                actual->failure == expected->failure;
        return true;
    }
    if (expected->template) {
        if (actual->template != expected->template) return false;
        for (unsigned i = 0; i < expected->type_arg_count; i++)
            if (type_has_generic(expected->type_args[i]) ?
                !seed_generic_accepts(ctx, call, actual->type_args[i], expected->type_args[i]) :
                actual->type_args[i] != expected->type_args[i]) return false;
        return true;
    }
    return false;
}

static void seed_replace_generic_annotations(Program *p, Node *node, Type **arguments) {
    if (!node) return;
    if (node->annotation && type_has_generic(node->annotation))
        node->annotation = specialize_type(p, node->annotation, arguments);
    for (unsigned i = 0; i < 8; i++)
        if (node->generic_arguments[i] && type_has_generic(node->generic_arguments[i]))
            node->generic_arguments[i] = specialize_type(p, node->generic_arguments[i], arguments);
    seed_replace_generic_annotations(p, node->a, arguments);
    seed_replace_generic_annotations(p, node->b, arguments);
    seed_replace_generic_annotations(p, node->c, arguments);
    seed_replace_generic_annotations(p, node->next, arguments);
}

static Node *seed_copy_node(Node *node) {
    if (!node) return NULL;
    Node *copy = allocate(sizeof(*copy));
    *copy = *node;
    copy->a = seed_copy_node(node->a); copy->b = seed_copy_node(node->b);
    copy->c = seed_copy_node(node->c); copy->next = seed_copy_node(node->next);
    copy->type = NULL; copy->symbol = NULL; copy->function = NULL;
    copy->arguments = NULL; copy->parameter = NULL; copy->arena = NULL;
    copy->origin_depth = 0; copy->stops = false;
    return copy;
}

static Field *seed_copy_params(Program *program, Field *field, Node *call) {
    Field *first = NULL, **tail = &first;
    for (; field; field = field->next) {
        Field *copy = allocate(sizeof(*copy)); *copy = *field; copy->next = NULL; copy->param_index = 0;
        if (seed_open_array(field->type)) {
            Node *argument = call->arguments[field->param_index];
            Node *expression = argument && argument->kind == N_NAMED_ARG ? argument->a : argument;
            if (!expression || expression->type->kind != T_ARRAY || expression->type->length == 0 ||
                expression->type->element !=
                    specialize_type(program, field->type->element, call->generic_arguments))
                h_fail("internal error: invalid array specialization");
            copy->type = expression->type;
        } else if (type_has_generic(field->type)) {
            copy->type = specialize_type(program, field->type,
                                         call->generic_arguments);
        }
        *tail = copy; tail = &copy->next;
    }
    return first;
}

static Function *seed_specialize(Check *ctx, Node *call, Function *base) {
    complete_generic_call(ctx->program, call, base);
    bool needs = false;
    for (Field *field = base->params; field; field = field->next) if (seed_open_array(field->type)) needs = true;
    if (base->generic_params) needs = true;
    if (!needs) return base;
    Field *params = seed_copy_params(ctx->program, base->params, call);
    for (Function *candidate = ctx->program->functions; candidate; candidate = candidate->next) {
        if (candidate->template != base) continue;
        bool same_types = true;
        for (Type *param = base->generic_params; param; param = param->next)
            if (candidate->generic_arguments[param->id] != call->generic_arguments[param->id]) same_types = false;
        if (!same_types) continue;
        Field *a = candidate->params, *b = params;
        while (a && b && a->type == b->type) { a = a->next; b = b->next; }
        if (!a && !b) return candidate;
    }
    unsigned count = 0;
    for (Function *candidate = ctx->program->functions; candidate; candidate = candidate->next)
        if (candidate->template == base) count++;
    if (count >= 128) error(ctx->program, call->span, "specialization limit exceeded (128 per function)");
    Function *copy = allocate(sizeof(*copy)); *copy = *base;
    for (Type *param = base->generic_params; param; param = param->next)
        copy->generic_arguments[param->id] = call->generic_arguments[param->id];
    copy->params = params; copy->body = seed_copy_node(base->body); copy->symbols = NULL;
    copy->generic_params = NULL;
    if (type_has_generic(base->result))
        copy->result = specialize_type(ctx->program, base->result, call->generic_arguments);
    seed_replace_generic_annotations(ctx->program, copy->body, call->generic_arguments);
    copy->template = base; copy->specialization_id = count + 1; copy->next = NULL;
    Function **tail = &ctx->program->functions; while (*tail) tail = &(*tail)->next; *tail = copy;
    return copy;
}

static Type *tag_payload(Program *p, Node *node, Type *type) {
    if (type->kind == T_OPTION) {
        if (is(node->span, "some")) return type->element;
        if (is(node->span, "none")) return NULL;
    }
    if (type->kind == T_RESULT) {
        if (is(node->span, "ok")) return type->element;
        if (is(node->span, "err")) return type->failure;
    }
    error(p, node->span, "invalid variant '%.*s' for %s",
          (int)node->span.len, node->span.data, type_name(type));
    return NULL;
}

static void check_match_subject(Check *ctx, Node *node, Type *type) {
    Program *p = ctx->program;
    if (type->kind != T_OPTION && type->kind != T_RESULT)
        error(p, node->a->span, "match requires an option or result");
    move_value(ctx, node->a, type);
    Node *first = NULL, *second = NULL;
    for (Node *arm = node->b; arm; arm = arm->next) {
        Type *payload = tag_payload(p, arm, type);
        if ((payload != NULL) != (arm->name.data != NULL))
            error(p, arm->span, "%s", payload ? "pattern requires a payload binding" :
                                                 "pattern does not accept a payload binding");
        Node **slot = is(arm->span, "some") || is(arm->span, "ok") ? &first : &second;
        if (*slot) error(p, arm->span, "duplicate match case");
        *slot = arm;
        arm->type = payload;
    }
    if (!first || !second)
        error(p, node->span, "match requires both %s cases", type->kind == T_OPTION ? "some and none" : "ok and err");
}

static Type *match_arm_type(Check *ctx, Node *arm, bool wants_value, int64_t origin) {
    Check inner = *ctx;
    inner.boundary = inner.scope;
    inner.scope_depth++;
    if (arm->type) {
        arm->symbol = bind(&inner, arm->name, arm->type, false);
        if (type_is_scoped(arm->type)) arm->symbol->origin_depth = origin;
    }
    return block_type(&inner, arm->a, true, wants_value);
}

static Type *conditional_type(Check *ctx, Node *node, bool wants_value) {
    Program *p = ctx->program;
    bool match = node->kind == N_MATCH_EXPR || node->kind == N_MATCH_STMT;
    Type *subject = value(ctx, node->a);
    if (match) check_match_subject(ctx, node, subject);
    else require_type(ctx, node->a->span, subject, primitive(p, T_BOOL));

    HString before = move_snapshot(ctx->scope);
    Node *yes_body = match ? node->b->a : node->b;
    Type *yes = match ? match_arm_type(ctx, node->b, wants_value, node->a->origin_depth) :
                        block_type(ctx, yes_body, false, wants_value);
    Node *no_arm = match ? node->b->next : NULL;
    Node *no_body = match ? no_arm->a : node->c;
    if (!no_body) {
        if (wants_value) error(p, node->span, "if expression requires an else branch");
        if (yes_body->stops) restore_moves(ctx->scope, before, false);
        return node->type = primitive(p, T_VOID);
    }
    HString after_yes = move_snapshot(ctx->scope);
    restore_moves(ctx->scope, before, false);
    Type *no;
    if (match) no = match_arm_type(ctx, no_arm, wants_value, node->a->origin_depth);
    else if (no_body->kind == N_BLOCK) no = block_type(ctx, no_body, false, wants_value);
    else no = conditional_type(ctx, no_body, wants_value);
    if (!yes_body->stops) restore_moves(ctx->scope, after_yes, !no_body->stops);
    node->stops = yes_body->stops && no_body->stops;
    if (!wants_value) return node->type = primitive(p, T_VOID);
    if (!yes_body->stops && !no_body->stops) require_type(ctx, no_body->span, no, yes);
    int64_t yes_depth = yes_body->stops ? 0 : yes_body->origin_depth;
    int64_t no_depth = no_body->stops ? 0 : no_body->origin_depth;
    node->origin_depth = yes_depth > no_depth ? yes_depth : no_depth;
    return node->type = yes_body->stops ? no : yes;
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

static Type *array_call(Check *ctx, Node *node) {
    Program *p = ctx->program;
    Node *owner = node->a, *item = owner ? owner->next : NULL;
    if (!owner || owner->kind == N_NAMED_ARG || is(node->span, "array_push") != (item != NULL) ||
        (item && (item->kind == N_NAMED_ARG || item->next)))
        error(p, node->span, "expected array_push(array, value), array_pop(array) or array_capacity(array)");
    Type *type = value(ctx, owner);
    if (type->kind != T_OWNED || type->element == p->buffer_type)
        error(p, owner->span, "expected an owned typed array");
    if (is(node->span, "array_capacity")) return primitive(p, T_INT);
    if (owner->kind != N_NAME || !owner->symbol->mutable)
        error(p, owner->span, "array mutation requires a var binding");
    if (!item) return type->element;
    require_type(ctx, item->span, value(ctx, item), type->element);
    check_escape(ctx, item, 0);
    if (owner->symbol->moved) error(p, owner->span, "array moved during push");
    return primitive(p, T_VOID);
}

static Type *memory_call(Check *ctx, Node *node, bool allocates) {
    Program *p = ctx->program;
    Node *first = node->a, *second = first ? first->next : NULL, *third = second ? second->next : NULL;
    if (allocates && second && !third && first->kind != N_NAMED_ARG && second->kind != N_NAMED_ARG) {
        Type *count = value(ctx, first);
        if (count->kind == T_ARENA) error(p, node->span, "expected three positional arguments");
        require_type(ctx, first->span, count, primitive(p, T_INT));
        Type *element = value(ctx, second);
        if (element->kind == T_VOID || type_forbids_copy(element))
            error(p, second->span, "buffer element must be a value type");
        automatic_collection(node);
        return scoped_type(p, T_OWNED, element);
    }
    if (!third || third->next || first->kind == N_NAMED_ARG ||
        second->kind == N_NAMED_ARG || third->kind == N_NAMED_ARG)
        error(p, node->span, "expected three positional arguments");
    Type *base = value(ctx, first);
    if (allocates) {
        if (base->kind != T_ARENA || first->kind != N_NAME)
            error(p, first->span, "alloc requires a lexical arena name");
    } else if (base->kind != T_OWNED && base->kind != T_VIEW) {
        error(p, first->span, "slice requires an owned handle or view");
    }
    Type *integer_type = primitive(p, T_INT);
    require_type(ctx, second->span, value(ctx, second), integer_type);
    Type *last = value(ctx, third);
    node->origin_depth = first->origin_depth;
    node->arena = first->arena;
    if (allocates) {
        if (last->kind == T_VOID || type_forbids_copy(last))
            error(p, third->span, "buffer element must be a value type");
        return scoped_type(p, T_OWNED, last);
    }
    require_type(ctx, third->span, last, integer_type);
    return scoped_type(p, T_VIEW, base->element);
}

static Type *relocate_call(Check *ctx, Node *node) {
    Program *p = ctx->program;
    Node *source = node->a, *destination = source ? source->next : NULL;
    if (!source || !destination || destination->next || source->kind == N_NAMED_ARG ||
        destination->kind == N_NAMED_ARG)
        error(p, node->span, "relocate expects two positional arena names");
    Type *from_type = value(ctx, source);
    Type *to_type = value(ctx, destination);
    if (from_type->kind != T_ARENA || to_type->kind != T_ARENA ||
        source->kind != N_NAME || destination->kind != N_NAME)
        error(p, node->span, "relocate expects two lexical arena names");
    Symbol *from = source->symbol, *to = destination->symbol;
    if (from->borrow_source) error(p, source->span, "cannot relocate a borrowed arena");
    if (from == to || from->scope_depth != to->scope_depth + 1)
        error(p, node->span, "relocation destination must be the enclosing arena");
    for (Symbol *symbol = ctx->scope; symbol; symbol = symbol->next) {
        if (symbol != from && symbol->arena == from) {
            symbol->arena = to;
            symbol->origin_depth = to->origin_depth;
        }
    }
    from->moved = true;
    return primitive(p, T_VOID);
}

static Type *call(Check *ctx, Node *node) {
    Program *p = ctx->program;
    Function *target = NULL;
    if (node->name.data) {
        Module *module = find_module(p, node->name);
        for (Function *candidate = p->functions; candidate; candidate = candidate->next)
            if (candidate->module == module && same(candidate->name, node->span)) {
                target = candidate;
                if (!target->public) error(p, node->span, "private member '%.*s'", (int)node->span.len, node->span.data);
                break;
            }
        if (!target) error(p, node->span, "unknown export '%.*s'", (int)node->span.len, node->span.data);
    } else target = find_function(p, node->span);
    if (!target) error(p, node->span, "undefined function '%.*s'", (int)node->span.len, node->span.data);
    node->function = target;
    prepare_generic_call(p, node, target);
    if (target->native && (is(node->span, "array_push") || is(node->span, "array_pop") ||
                           is(node->span, "array_capacity"))) return array_call(ctx, node);
    if (target->native && (is(node->span, "alloc") || is(node->span, "slice")))
        return memory_call(ctx, node, is(node->span, "alloc"));
    Node *arg = node->a;
    if (target->native && ((!arg && is(node->span, "buffer_new")) ||
        (arg && !arg->next && arg->kind != N_NAMED_ARG && is(node->span, "buffer_with_capacity")))) {
        if (arg) {
            Type *capacity = value(ctx, arg);
            if (capacity->kind == T_ARENA) error(p, node->span, "wrong argument count");
            require_type(ctx, arg->span, capacity, primitive(p, T_INT));
        }
        automatic_collection(node);
        return target->result;
    }
    if (is(node->span, "relocate")) return relocate_call(ctx, node);
    Field *positional = target->params;
    bool named = false;
    for (Node *arg = node->a; arg; arg = arg->next) {
        Field *parameter = positional;
        Node *expression = arg;
        if (arg->kind == N_NAMED_ARG) {
            named = true;
            Span name = arg->span;
            for (parameter = target->params; parameter && !same(parameter->name, name); parameter = parameter->next) {}
            if (!parameter)
                error(p, name, "unknown parameter '%.*s'", (int)name.len, name.data);
            if (bound_argument(node, parameter))
                error(p, name, "duplicate argument for parameter '%.*s'", (int)name.len, name.data);
            expression = arg->a;
        } else {
            if (named) error(p, arg->span, "positional argument after named argument");
            if (!parameter) error(p, node->span, "wrong argument count");
            positional = parameter->next;
        }
        Type *actual = value(ctx, expression);
        if (target->native && parameter->type->kind == T_VOID) {
            const char *reason = rule("print", actual, NULL, false);
            if (*reason) error(p, expression->span, "%s", reason);
        } else {
            if (!seed_generic_accepts(ctx, node, actual, parameter->type))
                require_type(ctx, expression->span, actual, parameter->type);
            bool buffer_borrow = target->native &&
                (is(node->span, "buffer_len") || is(node->span, "buffer_capacity") ||
                 is(node->span, "buffer_clear") || is(node->span, "buffer_pop") ||
                 is(node->span, "buffer_push") ||
                 is(node->span, "buffer_append") || is(node->span, "buffer_string")) &&
                parameter->type == scoped_type(p, T_OWNED, p->buffer_type);
            if (!buffer_borrow) move_value(ctx, expression, actual);
        }
        bind_argument(node, parameter, arg);
    }
    for (Field *parameter = named ? target->params : positional; parameter; parameter = parameter->next) {
        if (bound_argument(node, parameter)) continue;
        if (!parameter->default_value) {
            Span name = parameter->name;
            if (!name.data) error(p, node->span, "wrong argument count");
            error(p, node->span, "missing required argument '%.*s'", (int)name.len, name.data);
        }
        bind_argument(node, parameter, NULL);
    }
    for (Field *parameter = target->params; parameter; parameter = parameter->next) {
        if (!parameter->lifetime) continue;
        Node *argument = bound_argument(node, parameter);
        Node *arena = bound_argument(node, parameter->lifetime);
        if (argument->arena != arena->arena)
            error(p, argument->span, "value is not associated with required arena '%.*s'",
                  (int)parameter->lifetime->name.len, parameter->lifetime->name.data);
    }
    if (is(node->span, "buffer_push") && node->arguments[1] &&
        node->arguments[1]->kind == N_INT) {
        errno = 0;
        char *end = NULL;
        intmax_t byte = strtoimax(node->arguments[1]->span.data, &end, 10);
        if (errno == ERANGE || end != node->arguments[1]->span.data + node->arguments[1]->span.len ||
            byte < 0 || byte > 255)
            error(p, node->arguments[1]->span, "buffer byte must be in 0..255");
    }
    target = seed_specialize(ctx, node, target);
    node->function = target;
    if (target->result_lifetime) {
        Node *arena = bound_argument(node, target->result_lifetime);
        node->arena = arena->arena;
        node->origin_depth = arena->origin_depth;
    }
    if (is(node->span, "text_slice")) {
        node->arena = node->arguments[0]->arena;
        node->origin_depth = node->arguments[0]->origin_depth;
    }
    return target->result;
}

static Type *aggregate(Check *ctx, Node *node) {
    Program *p = ctx->program;
    if (node->kind == N_ARRAY) {
        if (!node->a) error(p, node->span, "empty array literals are unsupported");
        Type *element = value(ctx, node->a);
        if (element->kind == T_VOID) error(p, node->a->span, "array element cannot be void");
        if (type_forbids_copy(element)) error(p, node->a->span, "array element cannot be a scoped value");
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
        move_value(ctx, item->a, field->type);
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
    while ((node->kind == N_INDEX && (node->a->type->kind == T_ARRAY || node->a->type->kind == T_OWNED)) ||
           (node->kind == N_FIELD && node->a->type->kind == T_STRUCT))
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
    case N_STRING: case N_TEXT: type = primitive(p, T_STRING); break;
    case N_INTERPOLATION:
        for (Node *part = node->a; part; part = part->next) {
            TypeKind kind = value(ctx, part)->kind;
            if (kind < T_INT || kind > T_STRING)
                error(p, part->span, "interpolation requires int, float, bool, or string");
        }
        type = primitive(p, T_STRING);
        temporary_text(ctx, node);
        break;
    case N_NAME:
        node->symbol = lookup(ctx->scope, NULL, node->span);
        check_owner_access(ctx, node);
        if (!node->symbol && math_constant(p, node->span)) {
            type = primitive(p, T_FLOAT);
            break;
        }
        if (!node->symbol)
            error(p, node->span, "undefined binding '%.*s'", (int)node->span.len, node->span.data);
        if (node->symbol->moved)
            error(p, node->span, "use of moved %s '%.*s'",
                  (node->symbol->type->kind == T_ARENA || node->symbol->type->kind == T_OWNER) ? "arena owner" :
                  node->symbol->type->owner_field ? "owner struct" :
                  node->symbol->type->kind == T_OWNED ? "owned handle" : "tagged value",
                  (int)node->span.len, node->span.data);
        node->origin_depth = node->symbol->origin_depth;
        node->arena = node->symbol->arena;
        type = node->symbol->type;
        break;
    case N_CALL:
        type = call(ctx, node);
        break;
    case N_TAG: {
        type = node->annotation;
        if (type->kind != T_OPTION && type->kind != T_RESULT)
            error(p, node->span, "tag requires an option or result type");
        Type *payload = tag_payload(p, node, type);
        if ((payload != NULL) != (node->a != NULL))
            error(p, node->span, "%s", payload ? "variant requires a payload" : "variant does not accept a payload");
        if (payload) {
            require_type(ctx, node->a->span, value(ctx, node->a), payload);
            move_value(ctx, node->a, payload);
            node->origin_depth = node->a->origin_depth;
        }
        break;
    }
    case N_TRY: {
        Type *wrapped = value(ctx, node->a);
        if (wrapped->kind != T_OPTION && wrapped->kind != T_RESULT)
            error(p, node->span, "? requires an option or result");
        move_value(ctx, node->a, wrapped);
        node->origin_depth = node->a->origin_depth;
        if (node->b) {
            Type *fallback = value(ctx, node->b);
            if (!ctx->function->fresh_result) check_escape(ctx, node->b, 0);
            require_type(ctx, node->b->span, fallback, ctx->function->result);
        } else {
            Type *target = ctx->function->result;
            if (target->kind != wrapped->kind ||
                (wrapped->kind == T_RESULT && target->failure != wrapped->failure))
                error(p, node->span, "? cannot propagate %s from a function returning %s",
                      type_name(wrapped), type_name(target));
        }
        type = wrapped->element;
        break;
    }
    case N_IF_EXPR: case N_MATCH_EXPR:
        type = conditional_type(ctx, node, true);
        break;
    case N_ARRAY: case N_STRUCT:
        type = aggregate(ctx, node);
        break;
    case N_INDEX: {
        Type *base = value(ctx, node->a);
        if (base->kind != T_ARRAY && base->kind != T_OWNED && base->kind != T_VIEW)
            error(p, node->span, "indexing requires an array, owned handle, or view");
        require_type(ctx, node->b->span, value(ctx, node->b), primitive(p, T_INT));
        type = base->element;
        break;
    }
    case N_FIELD: {
        Type *base = value(ctx, node->a);
        if ((base->kind == T_STRING || base->kind == T_ARRAY || base->kind == T_OWNED || base->kind == T_VIEW) && is(node->span, "len")) {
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
        const char *reason = node->op == '~' ? (type->kind == T_INT ? "" : "bitwise complement requires an int operand") : rule(format("unary %s", spelling(node->op)), type, NULL, false);
        if (*reason) error(p, node->span, "%s", reason);
        break;
    }
    case N_BINARY: {
        Type *left = value(ctx, node->a);
        Type *right = value(ctx, node->b);
        type = binary_type(ctx, node->span, node->op, left, right);
        if (node->op == '+' && type->kind == T_STRING) temporary_text(ctx, node);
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
        check_escape(ctx, node->b, root->scope_depth);
        type = target;
        if (type_forbids_copy(target)) {
            move_value(ctx, node->b, actual);
            if (type_is_move_only(target)) {
                if (root->moved) error(p, node->span, "cannot move an owned handle into itself");
                type = primitive(p, T_VOID);
            } else {
                node->origin_depth = node->b->origin_depth;
            }
        }
        break;
    }
    default:
        h_fail("internal error: expected value");
    }
    ctx->expression_depth--;
    finish_value(p, node, type);
    return type;
}

static void tuple_values(Check *ctx, Node *group) {
    for (Node *item = group->a; item; item = item->next) {
        if (item->kind == N_TUPLE) { tuple_values(ctx, item); continue; }
        Type *type = value(ctx, item);
        if (type->kind != T_INT && type->kind != T_FLOAT && type->kind != T_BOOL)
            error(ctx->program, item->span, "tuple assignment currently requires int, float, or bool leaves");
    }
}

static bool same_shape(Type *a, Type *b) {
    if (a->kind != b->kind) return false;
    if (a->kind != T_TUPLE) return a == b;
    Field *left = a->fields, *right = b->fields;
    for (; left && right; left = left->next, right = right->next)
        if (!same_shape(left->type, right->type)) return false;
    return !left && !right;
}

static void tuple_return(Check *ctx, Node *group, Type *shape) {
    Node *item = group->a;
    Field *part = shape->fields;
    for (; item && part; item = item->next, part = part->next) {
        if ((item->kind == N_TUPLE) != (part->type->kind == T_TUPLE))
            error(ctx->program, item->span, "tuple shape mismatch");
        if (item->kind == N_TUPLE) tuple_return(ctx, item, part->type);
        else require_type(ctx, item->span, value(ctx, item), part->type);
    }
    if (item || part) error(ctx->program, group->span, "tuple shape mismatch");
}

static void tuple_call_targets(Check *ctx, Node *pattern, Type *shape, bool declare, bool mutable) {
    Node *target = pattern->a;
    Field *part = shape->fields;
    for (; target && part; target = target->next, part = part->next) {
        if ((target->kind == N_TUPLE) != (part->type->kind == T_TUPLE))
            error(ctx->program, target->span, "tuple shape mismatch");
        if (target->kind == N_TUPLE) { tuple_call_targets(ctx, target, part->type, declare, mutable); continue; }
        if (is(target->span, "_")) continue;
        if (declare) {
            target->type = part->type;
            target->symbol = bind(ctx, target->span, part->type, mutable);
        } else {
            Type *actual = value(ctx, target);
            if (!target->symbol->mutable) error(ctx->program, target->span, "cannot assign to val binding");
            require_type(ctx, target->span, part->type, actual);
        }
    }
    if (target || part) error(ctx->program, pattern->span, "tuple shape mismatch");
}

static void tuple_targets(Check *ctx, Node *pattern, Node *rhs, bool declare, bool mutable) {
    Node *target = pattern->a, *source = rhs->a;
    for (; target && source; target = target->next, source = source->next) {
        if ((target->kind == N_TUPLE) != (source->kind == N_TUPLE))
            error(ctx->program, target->span, "tuple shape mismatch");
        if (target->kind == N_TUPLE) { tuple_targets(ctx, target, source, declare, mutable); continue; }
        if (is(target->span, "_")) continue;
        if (declare) {
            target->type = source->type;
            target->symbol = bind(ctx, target->span, source->type, mutable);
        } else {
            Type *actual = value(ctx, target);
            if (!target->symbol->mutable) error(ctx->program, target->span, "cannot assign to val binding");
            require_type(ctx, source->span, source->type, actual);
        }
    }
    if (target || source) error(ctx->program, pattern->span, "tuple shape mismatch");
}

static void statement(Check *ctx, Node *node) {
    Program *p = ctx->program;
    switch (node->kind) {
    case N_DESTRUCT:
        if (node->b->kind == N_TUPLE) {
            tuple_values(ctx, node->b);
            tuple_targets(ctx, node->a, node->b, node->op != '=', node->mutable);
        } else {
            Type *result = value(ctx, node->b);
            if (result->kind != T_TUPLE) error(p, node->b->span, "destructuring requires a tuple return call or literal");
            tuple_call_targets(ctx, node->a, result, node->op != '=', node->mutable);
        }
        break;
    case N_BIND: {
        Type *actual = value(ctx, node->a);
        if (actual->kind == T_ARENA) error(p, node->a->span, "arena name can only be used by alloc");
        if (node->annotation) require_type(ctx, node->a->span, actual, node->annotation);
        move_value(ctx, node->a, actual);
        node->symbol = bind(ctx, node->span, actual, node->mutable);
        node->symbol->arena = node->a->arena;
        node->symbol->origin_depth = node->mutable && type_is_scoped(actual) ?
            ctx->scope_depth : node->a->origin_depth;
        break;
    }
    case N_ARENA: {
        Check inner = *ctx;
        inner.scope_depth++;
        inner.boundary = inner.scope;
        if (node->b && value(ctx, node->b)->kind != T_OWNER)
            error(p, node->b->span, "expected arena_owner");
        node->symbol = bind(&inner, node->span, &p->arena_type, false);
        if (node->b) node->symbol->borrow_source = node->b->symbol;
        node->symbol->origin_depth = inner.scope_depth;
        block_type(&inner, node->a, true, false);
        node->stops = node->a->stops;
        break;
    }
    case N_BLOCK:
        block_type(ctx, node, false, false);
        break;
    case N_EXPR:
        if (node->a->kind == N_IF_EXPR || node->a->kind == N_MATCH_EXPR) {
            node->a->kind = node->a->kind == N_MATCH_EXPR ? N_MATCH_STMT : N_IF_STMT;
            conditional_type(ctx, node->a, false);
        } else {
            value(ctx, node->a);
        }
        node->stops = node->a->stops;
        break;
    case N_IF_STMT: case N_MATCH_STMT:
        conditional_type(ctx, node, false);
        break;
    case N_LOOP: case N_RANGE: {
        Check inner = *ctx;
        inner.loops++;
        inner.scope_depth++;
        inner.loop_depth = inner.scope_depth;
        inner.boundary = inner.scope;
        if (node->kind == N_LOOP) {
            Check condition = *ctx;
            condition.loop_depth = inner.loop_depth;
            require_type(&condition, node->a->span, value(&condition, node->a), primitive(p, T_BOOL));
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
    case N_RETURN: {
        if (ctx->function->result->kind == T_TUPLE) {
            if (!node->a) error(p, node->span, "missing return value");
            if (node->a->kind == N_TUPLE) tuple_return(ctx, node->a, ctx->function->result);
            else {
                Type *actual_shape = value(ctx, node->a);
                if (actual_shape->kind != T_TUPLE || !same_shape(actual_shape, ctx->function->result))
                    error(p, node->a->span, "tuple return shape mismatch: expected %s, got %s",
                          type_name(ctx->function->result), type_name(actual_shape));
            }
            node->stops = true;
            break;
        }
        if (node->a && node->a->kind == N_TUPLE)
            error(p, node->a->span, "tuple return requires a multiple return signature");
        Type *actual = node->a ? value(ctx, node->a) : primitive(p, T_VOID);
        if (node->a) {
            if (ctx->function->result_lifetime) {
                Symbol *wanted = lookup(ctx->function->symbols, NULL, ctx->function->result_lifetime->name);
                if (node->a->arena != wanted->arena)
                    error(p, node->a->span, "returned value is not valid for the declared arena '%.*s'",
                          (int)ctx->function->result_lifetime->name.len,
                          ctx->function->result_lifetime->name.data);
            } else if (!ctx->function->fresh_result) check_escape(ctx, node->a, 0);
        }
        require_type(ctx, node->span, actual, ctx->function->result);
        node->stops = true;
        break;
    }
    default:
        h_fail("internal error: expected statement");
    }
}

#endif

static void order_type(Program *p, Type *type, unsigned depth) {
    if (type_has_generic(type)) return;
    bool tagged = type->kind == T_OPTION || type->kind == T_RESULT;
    if ((!tagged && type->kind != T_ARRAY && type->kind != T_STRUCT) || type->order > 0) return;
    if (type->order < 0) error(p, type->name, "recursive value type");
    if (depth > 256) error(p, type->name, "aggregate nesting exceeds 256 levels");
    type->order = -1;
    if (type->kind == T_ARRAY || tagged) {
        order_type(p, type->element, depth + 1);
        if (type->failure) order_type(p, type->failure, depth + 1);
    }
    else for (Field *field = type->fields; field; field = field->next) order_type(p, field->type, depth + 1);
    Type *payloads[] = {type->element, type->failure};
    for (unsigned i = 0; i < 2; i++) {
        Type *part = payloads[i];
        if (!part) continue;
        type->contains_text |= part->contains_text;
        type->contains_resource |= type_forbids_copy(part) || part->contains_resource;
    }
    for (Field *field = type->fields; field; field = field->next) {
        type->contains_text |= field->type->contains_text;
        type->contains_resource |= type_forbids_copy(field->type) || field->type->contains_resource;
    }
    type->order = ++p->order;
}

static void resolve_lifetimes(Program *p, Function *function) {
    for (Field *field = function->params; field; field = field->next) {
        if (!field->lifetime_name.data) continue;
        for (Field *candidate = function->params; candidate; candidate = candidate->next)
            if (same(candidate->name, field->lifetime_name)) field->lifetime = candidate;
        if (!field->lifetime || field->lifetime->type->kind != T_ARENA)
            error(p, field->lifetime_name, "lifetime association must name an arena parameter");
        if (!type_is_scoped(field->type))
            error(p, field->name, "only arena-backed parameters may use an in clause");
    }
    if (!function->result_lifetime_name.data) {
        function->fresh_result = !p->internal && function->body && function->result->kind == T_OWNED;
        if (type_is_scoped(function->result) && !function->result_lifetime && !function->fresh_result)
            error(p, function->name, "cannot return a scoped value");
        return;
    }
    for (Field *candidate = function->params; candidate; candidate = candidate->next)
        if (same(candidate->name, function->result_lifetime_name)) function->result_lifetime = candidate;
    if (!function->result_lifetime || function->result_lifetime->type->kind != T_ARENA)
        error(p, function->result_lifetime_name, "return lifetime must name an arena parameter");
    if (!type_is_scoped(function->result) && function->result->kind != T_STRING)
        error(p, function->name, "only arena-backed or temporary string return types may use an in clause");
}

#ifndef HELIO_HOSTED
static void check_constant(Check *ctx, Node *node) {
    Program *p = ctx->program;
    if (++ctx->expression_depth > 1024) error(p, node->span, "expression nesting exceeds 1024 nodes");
    switch (node->kind) {
    case N_INT: case N_REAL: case N_BOOL: case N_STRING: case N_TEXT:
        break;
    case N_TAG:
        if (node->a) check_constant(ctx, node->a);
        break;
    case N_UNARY: case N_FIELD:
        check_constant(ctx, node->a);
        break;
    case N_BINARY: case N_INDEX:
        check_constant(ctx, node->a);
        check_constant(ctx, node->b);
        break;
    case N_IF_EXPR:
        check_constant(ctx, node->a);
        check_constant(ctx, node->b);
        if (node->c) check_constant(ctx, node->c);
        break;
    case N_BLOCK:
        if (node->a) error(p, node->a->span, "default value must be a constant expression");
        if (!node->b) error(p, node->span, "default branch must produce a constant value");
        check_constant(ctx, node->b);
        break;
    case N_ARRAY: case N_STRUCT: case N_INTERPOLATION:
        for (Node *item = node->a; item; item = item->next)
            check_constant(ctx, node->kind == N_STRUCT ? item->a : item);
        break;
    case N_NAME:
        if (math_constant(p, node->span)) break;
        /* fall through */
    default:
        error(p, node->span, "default value must be a constant expression");
    }
    ctx->expression_depth--;
}
#endif

/* A parameter can both reach a result and be retained independently.
   Demand flows backwards from uses to all definitions of a binding. */
enum { TEXT_LOCAL = 0, TEXT_RETURNED = 1, TEXT_RETAINED = 2, TEXT_TO_RESULT = 4 };

static unsigned native_text_use(const char *name) {
#ifdef HELIO_HOSTED
    return (unsigned)h_f_native_text_use(h_string(name, strlen(name)));
#else
    if (!strcmp(name, "h_text_slice_checked") || !strcmp(name, "h_text_slice")) return TEXT_RETURNED;
    static const char *const readers[] = {
        "print", "println", "eprint", "eprintln", "h_text_byte_checked", "h_parse_int", "h_parse_float",
        "h_buffer_append_text", "h_read_file", "h_write_file", "h_file_open_read", "h_file_open_write",
        "h_file_open_append", "h_file_write"
    };
    for (size_t i = 0; i < sizeof(readers) / sizeof(*readers); i++)
        if (!strcmp(name, readers[i])) return TEXT_LOCAL;
    return TEXT_RETAINED;
#endif
}

typedef struct {
    Function *function;
    unsigned depth;
    bool first, changed, fallback, reporting;
    struct Pending *work;
    Program *program;
} StoragePlan;

static void plan_function_storage(Program *program, Function *function, unsigned depth);

static TextDemand argument_use(StoragePlan *plan, Function *callee, Node *arg, TextDemand result, TextDemand local) {
    Node *value = arg->kind == N_NAMED_ARG ? arg->a : arg;
    if (!value->type) return (TextDemand){TEXT_RETAINED, 0};
    if (!value->type->contains_text) return local;
    unsigned use;
    if (callee->native) use = native_text_use(callee->native);
    else {
        // Recursion and unusually deep call chains keep the safe lifetime.
        if (!callee->body || callee->planning_storage || plan->depth >= 32 || !arg->parameter)
            return (TextDemand){TEXT_RETAINED, 0};
        plan_function_storage(plan->program, callee, plan->depth + 1);
        Field *param = callee->params;
        while (param && param->param_index != arg->parameter->param_index) param = param->next;
        use = param ? param->text_use : TEXT_RETAINED;
    }
    TextDemand demand = (use & TEXT_RETURNED) ? result : local;
    demand.flags |= use & TEXT_RETAINED;
    return demand;
}

typedef struct StorageLoop {
    Node *node;
    unsigned depth;
    struct StorageLoop *outer;
} StorageLoop;
// Keep producer identity independent of lexical capability checks. Edges
// describe possible definitions, including back edges and pre-move aliases.
typedef struct Flow {
    Origin *target;
    struct Flow *next;
} Flow;

typedef struct Pending {
    Origin *origin;
    Node *source;
    struct Pending *next;
} Pending;

static void add_source(Pending **work, Origin *origin, Node *source) {
    for (Producer *p = origin->sources; p; p = p->next)
        if (p->source == source) return;
    Producer *p = allocate(sizeof(*p));
    *p = (Producer){source, origin->sources};
    origin->sources = p;
    Pending *item = allocate(sizeof(*item));
    *item = (Pending){origin, source, *work};
    *work = item;
}

static void flows(Origin *from, Origin *to) {
    Flow *edge = allocate(sizeof(*edge));
    *edge = (Flow){to, from->uses};
    from->uses = edge;
}

static void bind_origin(Node *value, Symbol *symbol, unsigned depth) {
    if (!symbol || !type_is_scoped(symbol->type)) return;
    symbol->origin.binding = true;
    symbol->origin.loop_depth = depth;
    flows(&value->origin, &symbol->origin);
}

static bool automatic_source(Node *node) {
    return node->collection_form == COLLECTION_AUTOMATIC || node->collection_form == COLLECTION_FRESH_CALL;
}

static void collection_flow(Node *node, Pending **work, unsigned depth) {
    Node *a = node->a, *b = node->b;
    if (node->kind == N_BIND) {
        bind_origin(a, node->symbol, depth);
        return;
    }
    if (node->kind == N_ASSIGN && a->kind == N_NAME && type_is_scoped(a->type))
        flows(&b->origin, &a->symbol->origin);
    if (node->kind == N_MATCH_EXPR || node->kind == N_MATCH_STMT)
        for (Node *arm = b; arm; arm = arm->next)
            bind_origin(a, arm->symbol, depth);
    if (!node->type || !type_is_scoped(node->type)) return;
    Origin *out = &node->origin;
    switch (node->kind) {
    case N_CALL: {
        const char *name = node->function->native;
        if (name && !strcmp(name, "h_view_slice")) {
            flows(&a->origin, out);
            break;
        }
        if (name && (!strcmp(name, "h_arena_fill") || !strcmp(name, "h_buffer_new") ||
                          !strcmp(name, "h_buffer_with_capacity"))) {
            out->loop_depth = depth;
            if (node->collection_form != COLLECTION_AUTOMATIC) {
                node->collection_form = COLLECTION_EXPLICIT;
                node->placement = STORAGE_EXPLICIT;
            }
        } else if (node->collection_form == COLLECTION_FRESH_CALL) {
            out->loop_depth = depth;
        }
        // Include explicit result contracts so mixed joins cannot appear automatic.
        add_source(work, out, node);
        break;
    }
    case N_NAME:
        if (node->symbol && node->symbol->origin.binding) flows(&node->symbol->origin, out);
        else add_source(work, out, node); // Incoming handle.
        break;
    case N_IF_EXPR:
        flows(&node->c->origin, out);
        flows(&b->origin, out);
        break;
    case N_MATCH_EXPR:
        for (Node *arm = b; arm; arm = arm->next) {
            flows(&arm->a->origin, out);
        }
        break;
    case N_ASSIGN: case N_BLOCK:
        if (b && !node->stops) flows(&b->origin, out);
        break;
    case N_TRY: case N_TAG: case N_NAMED_ARG:
        if (node->kind == N_TAG && a && !type_is_scoped(a->type) && a->type->contains_text)
            add_source(work, out, node); // An alternate payload can carry lexical text.
        if (a) flows(&a->origin, out);
        break;
    default: add_source(work, out, node); break;
    }
}

static void propagate_sources(Pending *work) {
    while (work) {
        Pending *item = work;
        work = item->next;
        // Each binding constrains every reaching allocation, even after a move.
        if (item->origin->binding && automatic_source(item->source) &&
            item->origin->loop_depth < item->source->origin.loop_depth)
            item->source->origin.loop_depth = item->origin->loop_depth;
        for (Flow *edge = item->origin->uses; edge; edge = edge->next)
            add_source(&work, edge->target, item->source);
    }
}


// Use the same return edges as C emission, including fallback returns. A
// producer can feed several exits, but needs only one caller destination.
static void record_owned_return(Program *program, Function *function, Node *value) {
    if (!value || value->stops) return;
    if (!value->origin.sources)
        error(program, value->span, "cannot prove a fresh owned result");
    for (Producer *p = value->origin.sources; p; p = p->next) {
        Node *source = p->source;
        if (!automatic_source(source))
            error(program, value->span, "owned result must come from a fresh automatic allocation");
        if (source->placement == STORAGE_RESULT) continue;
        source->placement = STORAGE_RESULT;
        Producer *entry = allocate(sizeof(*entry));
        *entry = (Producer){source, function->return_sources};
        function->return_sources = entry;
    }
}

static void collect_owned_returns(Program *program, Function *function, Node *node) {
    if (!node) return;
    if (node->kind == N_RETURN) record_owned_return(program, function, node->a);
    if (node->kind == N_TRY && node->b) record_owned_return(program, function, node->b);
    for (Node *child = node->a; child; child = child->next) {
        collect_owned_returns(program, function, child);
        if (node->kind == N_BLOCK && child->stops) return;
    }
    for (Node *child = node->b; child; child = child->next)
        collect_owned_returns(program, function, child);
    collect_owned_returns(program, function, node->c);
    if (node == function->body) record_owned_return(program, function, node->b);
}

// A union of definitions alone can include an overwritten initializer.
// Check that a return can also be reached without completing an unproven
// call. The return value describes fallthrough. Early exits set *returned.
static bool fresh_path(Node *node, bool *returned) {
    if (!node) return true;
    for (Node *item = node->a; item; item = item->next)
        if (!fresh_path(item, returned)) return false;
    switch (node->kind) {
    case N_CALL:
        return !node->function->fresh_result || node->function->fresh_proven;
    case N_RETURN:
        *returned = true;
        return false;
    case N_BREAK: case N_CONTINUE:
        return false;
    case N_IF_EXPR: case N_IF_STMT: {
        bool yes = fresh_path(node->b, returned);
        return fresh_path(node->c, returned) || yes;
    }
    case N_MATCH_EXPR: case N_MATCH_STMT: {
        bool continues = false;
        for (Node *arm = node->b; arm; arm = arm->next)
            continues |= fresh_path(arm->a, returned);
        return continues;
    }
    case N_TRY:
        if (node->b && fresh_path(node->b, returned)) *returned = true;
        return true;
    case N_LOOP: case N_RANGE:
        if (!fresh_path(node->b, returned)) return false;
        fresh_path(node->c, returned);
        return true; // The body may execute zero times.
    case N_BINARY:
        if (node->op == AND || node->op == OR) {
            fresh_path(node->b, returned);
            return true;
        }
        break;
    default: break;
    }
    return fresh_path(node->b, returned) && fresh_path(node->c, returned);
}

// Every edge has already been checked for admissible provenance. Require
// a path to a concrete constructor as well, even for mutual recursion.
static void prove_owned_results(Program *program) {
    bool changed;
    do {
        changed = false;
        for (Function *f = program->functions; f; f = f->next) {
            if (!f->fresh_result || f->fresh_proven || is_specialization_template(f)) continue;
            bool returned = false;
            if (!fresh_path(f->body, &returned) && !returned) continue;
            for (Producer *p = f->return_sources; p; p = p->next) {
                Node *source = p->source;
                if (source->collection_form == COLLECTION_AUTOMATIC || source->function->fresh_proven) {
                    f->fresh_proven = changed = true;
                    break;
                }
            }
        }
    } while (changed);
    for (Function *f = program->functions; f; f = f->next)
        if (f->fresh_result && !f->fresh_proven && !is_specialization_template(f))
            error(program, f->name, "owned result has no concrete fresh allocation");
}

static TextDemand join_text(TextDemand a, TextDemand b) {
    return (TextDemand){a.flags | b.flags, a.depth < b.depth ? a.depth : b.depth};
}

static void place_local(StoragePlan *plan, Node *node, unsigned depth, StorageLoop *loop) {
    if (depth) {
        while (loop->depth > depth) loop = loop->outer;
        node->placement = STORAGE_ITERATION;
        node->storage_iteration = loop->node;
        loop->node->needs_storage_arena = true;
    } else {
        node->placement = STORAGE_FUNCTION;
        plan->function->needs_storage_arena = true;
    }
}

static void place_text(StoragePlan *plan, Node *node, TextDemand use, StorageLoop *loop, bool explicit_arena) {
    if (explicit_arena) node->placement = STORAGE_EXPLICIT;
    else if (use.flags == TEXT_TO_RESULT && !plan->fallback) node->placement = STORAGE_RESULT;
    else if (use.flags || plan->fallback) node->placement = STORAGE_PROCESS;
    else place_local(plan, node, use.depth, loop);
#ifdef HELIO_TEXT_REPORT
    if (plan->reporting) {
        const char *lifetime = node->placement == STORAGE_FUNCTION ? "function" :
            node->placement == STORAGE_ITERATION ? "iteration" :
            node->placement == STORAGE_RESULT ? "result" :
            node->placement == STORAGE_EXPLICIT ? "explicit" : "process";
        const char *reason = explicit_arena ? "lexical arena" :
            node->placement == STORAGE_RESULT ? "caller destination" :
            node->placement != STORAGE_PROCESS ? "local use" : plan->fallback ? "analysis limit" :
            (use.flags & TEXT_RETAINED) ? "retained or unknown" : "returned";
        fprintf(stderr, "%.*s:%d:%d %s text (%s)\n", (int)plan->function->name.len,
                plan->function->name.data, node->span.line, node->span.col, lifetime, reason);
    }
#endif
}

static bool produces_text(Node *call) {
    const char *name = call->function->native;
    return call->function->result_arena ||
        (name && (!strcmp(name, "h_buffer_string") || !strcmp(name, "h_read_file") ||
                  !strcmp(name, "h_read_line") || !strcmp(name, "h_file_read_line")));
}

static bool automatic_owner(Node *owner) {
    if (!owner->origin.sources) return false;
    for (Producer *p = owner->origin.sources; p; p = p->next)
        if (!automatic_source(p->source)) return false;
    return true;
}

static Node *indexed_owner(Node *target) {
    while (target->kind == N_FIELD || target->kind == N_INDEX) {
        if (target->kind == N_INDEX && target->a->type->kind == T_OWNED)
            return target->a;
        target = target->a;
    }
    return NULL;
}

static void demand_text(StoragePlan *plan, Node *node, TextDemand use, StorageLoop *loop) {
    if (!node) return;
    if (plan->first) collection_flow(node, &plan->work, loop ? loop->depth : 0);
    if (node->deferred_escape) {
        if (plan->first) plan->changed = true;
        else {
            Producer *p = node->origin.sources;
            if (!p) error(plan->program, node->span, "scoped value would escape its arena");
            for (; p; p = p->next)
                if (!automatic_source(p->source))
                    error(plan->program, node->span, "scoped value would escape its arena");
        }
    }
    if (automatic_source(node)) {
        if (plan->first) plan->changed = true;
        else if (node->placement != STORAGE_RESULT) place_local(plan, node, plan->fallback ? 0 : node->origin.loop_depth, loop);
    }
#ifdef HELIO_TEXT_REPORT
    if (plan->reporting) {
        Span fn = plan->function->name;
        if (automatic_source(node))
            fprintf(stderr, "%.*s:%d:%d %s collection (omitted arena)\n",
                    (int)fn.len, fn.data, node->span.line, node->span.col,
                    node->placement == STORAGE_RESULT ? "result" : node->placement == STORAGE_ITERATION ? "iteration" : "function");
        if (node->collection_form == COLLECTION_EXPLICIT)
            fprintf(stderr, "%.*s:%d:%d explicit collection (arena argument)\n",
                    (int)fn.len, fn.data, node->span.line, node->span.col);
        if (node->kind == N_BIND) {
            for (Producer *p = node->symbol->origin.sources; p; p = p->next)
                fprintf(stderr, "%.*s:%d:%d binding %.*s (producer %d:%d)\n",
                        (int)fn.len, fn.data, node->span.line, node->span.col,
                        (int)node->symbol->name.len, node->symbol->name.data,
                        p->source->span.line, p->source->span.col);
        }
    }
#endif
    TextDemand local = {TEXT_LOCAL, loop ? loop->depth : 0};
    TextDemand returned = {plan->function->result_arena ? TEXT_TO_RESULT : TEXT_RETURNED, 0};
    Node *a = node->a, *b = node->b;
    if (node->type && node->type->contains_text &&
        ((node->kind == N_INDEX && a->type->kind != T_ARRAY) ||
         (node->kind == N_CALL && node->function->native && is(node->span, "array_pop")))) {
        node->copy_element = true;
        place_text(plan, node, use, loop, false);
        use = local;
    }
    // Constructors propagate the destination to their leaves. Stop at an
    // alias and copy its value before teardown, without changing the lifetime
    // demanded by other uses of the same source (including retaining stores).
    if (use.flags == TEXT_TO_RESULT && node->type && node->type->contains_text &&
        (node->kind == N_NAME || node->kind == N_FIELD || node->kind == N_INDEX ||
         node->kind == N_ASSIGN || node->kind == N_TRY ||
         (node->kind == N_CALL && !produces_text(node)))) {
        node->copy_result = true;
        use = local;
    }
    switch (node->kind) {
    case N_DESTRUCT:
        demand_text(plan, b, local, loop);
        break;
    case N_TUPLE:
        for (Node *item = a; item; item = item->next) demand_text(plan, item, local, loop);
        break;
    case N_BLOCK:
        for (Node *item = a; item; item = item->next) demand_text(plan, item, local, loop);
        demand_text(plan, b, use, loop);
        break;
    case N_RETURN:
        demand_text(plan, a, returned, loop);
        break;
    case N_BIND:
        if (plan->first) node->symbol->text_use = local;
        demand_text(plan, a, node->symbol->text_use, loop);
        break;
    case N_NAME:
        if (node->symbol && node->symbol->type->contains_text) {
            TextDemand *old = &node->symbol->text_use;
            TextDemand merged = join_text(*old, use);
            if (old->flags != merged.flags || old->depth != merged.depth) {
                *old = merged;
                plan->changed = true;
            }
        }
        break;
    case N_ASSIGN: {
        Node *owner = indexed_owner(a);
        node->store_element = owner && b->type->contains_text && automatic_owner(owner);
        // A projected store may write through a caller-owned handle.
        if (plan->first && owner) plan->changed = true;
        if (a->kind == N_NAME) use = join_text(use, a->symbol->text_use);
        else if (!node->store_element && !(plan->first && owner)) use.flags |= TEXT_RETAINED;
        demand_text(plan, a, local, loop);
        if (node->op == ADD_EQ && node->type->kind == T_STRING) {
            // += allocates in the emitter and carries no temporary_text provenance.
            bool explicit_arena = false;
            for (Node *scope = node->parent; scope; scope = scope->parent)
                if (scope->kind == N_ARENA) explicit_arena = true;
            for (Field *p = plan->function->params; p; p = p->next)
                if (p->type->kind == T_ARENA) explicit_arena = true;
            place_text(plan, node, use, loop, explicit_arena);
            use = local; // concatenation copies both inputs
        }
        demand_text(plan, b, use, loop);
        break;
    }
    case N_IF_STMT: case N_IF_EXPR:
        demand_text(plan, a, local, loop);
        demand_text(plan, b, use, loop);
        demand_text(plan, node->c, use, loop);
        break;
    case N_MATCH_STMT: case N_MATCH_EXPR: {
        TextDemand subject = local;
        for (Node *arm = b; arm; arm = arm->next) {
            if (plan->first && arm->symbol) arm->symbol->text_use = local;
            demand_text(plan, arm->a, use, loop);
            if (arm->symbol) subject = join_text(subject, arm->symbol->text_use);
        }
        demand_text(plan, a, subject, loop);
        break;
    }
    case N_TRY:
        // Propagation is an implicit return. A scoped error needs the same
        // explicit destination proof as an ordinary scoped return.
        if (!b && a->type->failure && type_is_scoped(a->type->failure)) {
            if (plan->first) plan->changed = true;
            else {
                Field *lifetime = plan->function->result_lifetime;
                Symbol *dst = lifetime ? lookup(plan->function->symbols, NULL, lifetime->name) : NULL;
                for (Producer *p = a->origin.sources; p; p = p->next) {
                    Node *source = p->source;
                    if (!dst || source->arena != dst->arena)
                        error(plan->program, node->span, "cannot propagate scoped storage from %d:%d outside its arena",
                              source->span.line, source->span.col);
                }
            }
        }
        if (!b && !plan->function->result_arena && a->type->failure && a->type->failure->contains_text)
            use.flags |= TEXT_RETURNED;
        demand_text(plan, a, use, loop);
        demand_text(plan, b, returned, loop);
        break;
    case N_FIELD: case N_INDEX:
        demand_text(plan, a, node->type->contains_text ? use : local, loop);
        demand_text(plan, b, local, loop);
        break;
    case N_ARRAY: case N_STRUCT: case N_INTERPOLATION:
        if (node->kind == N_INTERPOLATION) {
            place_text(plan, node, use, loop, node->arena != NULL);
            use = local;
        }
        for (Node *item = a; item; item = item->next) demand_text(plan, item, use, loop);
        break;
    case N_BINARY:
        if (node->op == '+' && node->type->kind == T_STRING)
            place_text(plan, node, use, loop, node->arena != NULL);
        demand_text(plan, a, local, loop);
        demand_text(plan, b, local, loop);
        break;
    case N_CALL: {
        Function *callee = node->function;
        bool push = callee->native && is(node->span, "array_push");
        node->store_element = push && automatic_owner(a);
        // Wait for origin propagation before marking a pushed value retained.
        if (plan->first && push) plan->changed = true;
        if (node->collection_form == COLLECTION_AUTOMATIC || node->store_element ||
            (plan->first && push)) {
            for (Node *arg = a; arg; arg = arg->next) demand_text(plan, arg, local, loop);
            break;
        }
        if (produces_text(node)) place_text(plan, node, use, loop, false);
        for (Node *arg = a; arg; arg = arg->next)
            demand_text(plan, arg, argument_use(plan, callee, arg, use, local), loop);
        break;
    }
    case N_LOOP: case N_RANGE: {
        StorageLoop inner = {node, local.depth + 1, loop};
        TextDemand iteration = {TEXT_LOCAL, inner.depth};
        node->needs_storage_arena = false;
        if (node->kind == N_RANGE) {
            demand_text(plan, a, local, loop);
            demand_text(plan, b, local, loop);
        } else demand_text(plan, a, iteration, &inner);
        demand_text(plan, node->c, iteration, &inner);
        break;
    }
    case N_INIT: case N_TAG: case N_NAMED_ARG: case N_EXPR: case N_UNARY: case N_ARENA:
        demand_text(plan, a, use, loop);
        break;
    case N_BREAK: case N_CONTINUE: case N_INT: case N_REAL: case N_STRING: case N_BOOL:
    case N_TEXT: case N_ARM:
        break;
    }
}

static void plan_function_storage(Program *program, Function *function, unsigned depth) {
    if (function->storage_planned) return;
    function->planning_storage = true;
    StoragePlan plan = {.program = program, .function = function, .depth = depth};
    // Revisit reads across branches, reassignments and loop back edges.
    // Bound compile time on long alias chains by retaining unresolved text.
    TextDemand result = {function->result->contains_text ? TEXT_RETURNED : TEXT_LOCAL, 0};
    if (function->result_arena) result.flags = TEXT_TO_RESULT;
    for (unsigned pass = 0; ; pass++) {
        plan.first = pass == 0;
        plan.fallback = pass == 64;
        plan.changed = function->needs_storage_arena = false;
        demand_text(&plan, function->body, result, NULL);
        if (plan.first) {
            propagate_sources(plan.work);
            if (function->fresh_result) collect_owned_returns(program, function, function->body);
        }
        if (!plan.changed || plan.fallback) break;
    }
#ifdef HELIO_TEXT_REPORT
    plan.first = false;
    plan.reporting = true;
    demand_text(&plan, function->body, result, NULL);
#endif
    for (Field *field = function->params; field; field = field->next) {
        if (!field->type->contains_text) continue;
        Symbol *param = lookup(function->symbols, NULL, field->name);
        field->text_use = plan.fallback || !param ? TEXT_RETAINED : param->text_use.flags;
    }
    function->planning_storage = false;
    function->storage_planned = true;
}

void check(Program *p) {
    p->entry = find_function(p, (Span){.data = "main", .len = 4});
    if (!p->entry) error(p, whole(p), "missing main function");
#ifdef HELIO_HOSTED
    Check ctx = {.program = p};
    Check *outer = active_check;
    active_check = &ctx;
    h_f_check_entry(host_handle(check_handles(), p->entry, HANDLE_FUNCTION));
#else
    if (p->entry->params || (p->entry->result->kind != T_INT && p->entry->result->kind != T_VOID))
        error(p, p->entry->name, "main must take no parameters and return int or void");
#endif

    for (Type *type = p->types; type; type = type->next)
        if (!type->declared) error(p, type->name, "undefined type '%.*s'", (int)type->name.len, type->name.data);

    for (Type *type = p->types; type; type = type->next)
        for (Field *field = type->fields; field; field = field->next)
            reject_bare_generic_struct(p, field->type, field->name, 0);
    for (Function *function = p->functions; function; function = function->next) {
        reject_bare_generic_struct(p, function->result, function->name, 0);
        for (Field *field = function->params; field; field = field->next)
            reject_bare_generic_struct(p, field->type, field->name, 0);
        reject_bare_generic_annotations(p, function->body);
    }

    resolve_owner_fields(p);
    // Validate defaults once in an empty scope before any body can use them.
    for (Function *function = p->functions; function; function = function->next) {
        if (is(function->name, "main") && function->module && function->module != module_for_source(p, &p->input))
            error(p, function->name, "imported modules may not define main");
        resolve_lifetimes(p, function);
        for (Field *field = function->params; field; field = field->next)
            field->param_index = function->param_count++;
        if (!function->body) continue;
#ifdef HELIO_HOSTED
        h_f_check_defaults(host_handle(check_handles(), function, HANDLE_FUNCTION));
#else
        if (type_is_scoped(function->result) && !function->result_lifetime && !function->fresh_result)
            error(p, function->name, "cannot return a scoped value");
        Check defaults = {.program = p, .function = function, .scope_depth = 1};
        for (Field *field = function->params; field; field = field->next) {
            Node *initial = field->default_value;
            if (!initial) continue;
            check_constant(&defaults, initial);
            require_type(&defaults, initial->span, value(&defaults, initial), field->type);
        }
#endif
    }
    for (Function *function = p->functions; function; function = function->next) {
        if (!function->body) continue;
        if (is_specialization_template(function)) continue;
        link_parents(function->body, NULL);
#ifdef HELIO_HOSTED
        h_f_check_function(host_handle(check_handles(), function, HANDLE_FUNCTION));
#else
        Check ctx = {.program = p, .function = function, .scope_depth = 1};
        for (Field *field = function->params; field; field = field->next) {
            Symbol *symbol = bind(&ctx, field->name, field->type, false);
            if (type_is_scoped(field->type)) symbol->origin_depth = 1;
            if (field->lifetime) {
                Symbol *arena = lookup(ctx.scope, NULL, field->lifetime->name);
                symbol->arena = arena->arena;
            }
        }
        function->symbols = ctx.scope;
        Type *result = block_type(&ctx, function->body, true,
                                  function->result->kind != T_VOID && function->result->kind != T_TUPLE);
        if (function->result->kind == T_TUPLE && !function->body->stops)
            error(p, function->name, "missing return value");
        if (!function->body->stops && function->result->kind != T_VOID) {
            if (!function->body->b) error(p, function->name, "missing return value");
            require_type(&ctx, function->body->b->span, result, function->result);
            if (function->result_lifetime) {
                Symbol *arena = lookup(ctx.scope, NULL, function->result_lifetime->name);
                if (function->body->b->arena != arena->arena)
                    error(p, function->body->b->span, "returned value is not valid for the declared arena '%.*s'",
                          (int)function->result_lifetime->name.len, function->result_lifetime->name.data);
            }
        }
#endif
    }
    primitive(p, T_STRING)->contains_text = true;
    for (Type *type = p->types; type; type = type->next) order_type(p, type, 0);
    // Reading a text element would copy a pointer that could outlive the owner.
    for (Type *type = p->types; type; type = type->next) {
        if (!type->owner_field) continue;
        for (Field *field = type->fields; field; field = field->next)
            if (field->lifetime && field->type->element && field->type->element->contains_text)
                error(p, field->name, "arena-backed field elements cannot contain strings");
    }
    // Fix the ABI for the entire call graph before visiting recursive calls.
    // The compiler bundle is called directly by C through the existing ABI.
    for (Function *f = p->functions; f; f = f->next) {
        if (p->internal || !f->body || f->native || f == p->entry || f->result_lifetime ||
            is_specialization_template(f)) continue;
        f->result_arena = f->result->contains_text && !type_forbids_copy(f->result) &&
                          !f->result->contains_resource;
    }
    for (Function *function = p->functions; function; function = function->next)
        if (function->body && !is_specialization_template(function)) plan_function_storage(p, function, 0);
    prove_owned_results(p);
#ifdef HELIO_HOSTED
    active_check = outer;
#endif
}
