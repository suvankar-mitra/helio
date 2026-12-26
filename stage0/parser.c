#include "helio_host.h"
#include "helio.h"

// A bridge for the hosted frontend. The seed grammar is linked only into Stage 0.
typedef struct {
    Program *program;
    const Source *source;
    HBuffer line_starts, handles;
    Function **function_tail;
    int64_t slots[4];
} ParseBridge;

static ParseBridge *bridge;

void h_f_parse_source(HString source);

static Span compiler_span(int64_t start, int64_t width) {
    const Source *source = bridge->source;
    if (start < 0 || (uint64_t)start > source->text.len || width < 0 ||
        (uint64_t)width > source->text.len - (size_t)start + 1)
        h_fail("internal error: invalid source span");

    size_t low = 0, high = bridge->line_starts.len / sizeof(size_t);
    const size_t *offsets = (const size_t *)bridge->line_starts.data;
    while (high - low > 1) {
        size_t mid = low + (high - low) / 2;
        if (offsets[mid] <= (uint64_t)start) low = mid;
        else high = mid;
    }
    return (Span){source->text.data + start, (size_t)width,
                  (int)(low + 1), (int)((size_t)start - offsets[low] + 1), source};
}

static int64_t handle(void *record, HandleKind kind) {
    return host_handle(&bridge->handles, record, kind);
}

static void *record(int64_t id, HandleKind kind) {
    return host_record(&bridge->handles, id, kind);
}

void h_compiler_parse_error(int64_t start, int64_t width, HString message) {
    error(bridge->program, compiler_span(start, width), "%.*s", (int)message.len, message.data);
}

int64_t h_compiler_parse_get(int64_t slot) {
    return bridge->slots[h_index(slot, 4, "internal error: invalid parser slot")];
}

void h_compiler_parse_set(int64_t slot, int64_t value) {
    bridge->slots[h_index(slot, 4, "internal error: invalid parser slot")] = value;
}

bool h_compiler_valid_float(int64_t start, int64_t width) {
    return valid_float(compiler_span(start, width));
}

int64_t h_compiler_node(HString tag, int64_t start, int64_t width) {
    Span name = {.data = tag.data, .len = tag.len};
    for (int i = N_BLOCK; i <= N_DESTRUCT; i++) {
        if (is(name, node_kind_name((NodeKind)i))) {
            Node *node = allocate(sizeof(*node));
            *node = (Node){.kind = (NodeKind)i, .span = compiler_span(start, width)};
            return handle(node, HANDLE_NODE);
        }
    }
    h_fail("internal error: invalid AST node kind");
    return 0;
}

void h_compiler_node_children(int64_t id, int64_t a, int64_t b, int64_t c) {
    Node *node = record(id, HANDLE_NODE);
    node->a = record(a, HANDLE_NODE);
    node->b = record(b, HANDLE_NODE);
    node->c = record(c, HANDLE_NODE);
}

void h_compiler_node_link(int64_t id, int64_t next) {
    Node *node = record(id, HANDLE_NODE);
    node->next = record(next, HANDLE_NODE);
}

void h_compiler_node_detail(int64_t id, int64_t op, int64_t type, bool mutable) {
    Node *node = record(id, HANDLE_NODE);
    node->op = (int)op;
    node->annotation = record(type, HANDLE_TYPE);
    node->mutable = mutable;
}

void h_compiler_node_name(int64_t id, int64_t start, int64_t width) {
    Node *node = record(id, HANDLE_NODE);
    node->name = compiler_span(start, width);
}

void h_compiler_branch_statement(int64_t id) {
    Node *node = record(id, HANDLE_NODE);
    node->kind = node->kind == N_MATCH_EXPR ? N_MATCH_STMT : N_IF_STMT;
}

int64_t h_compiler_named_type(int64_t start, int64_t width) {
    return handle(named_type(bridge->program, compiler_span(start, width)), HANDLE_TYPE);
}
void h_compiler_generic_type(int64_t start, int64_t width) {
    declare_generic_type(bridge->program, compiler_span(start, width));
}
void h_compiler_generic_default(int64_t id) {
    Type *param = bridge->program->generic_params;
    while (param->next) param = param->next;
    param->default_type = record(id, HANDLE_TYPE);
    if (type_has_generic(param->default_type))
        error(bridge->program, param->name, "type parameter default must be concrete");
    if (!generic_value_type(param->default_type, 0))
        error(bridge->program, param->name, "type parameter default must be an unscoped value type");
}
void h_compiler_call_type_arg(int64_t call_id, int64_t type_id) {
    Node *call = record(call_id, HANDLE_NODE);
    unsigned count = call->op;
    if (count == 8) error(bridge->program, call->span, "generic function supports at most 8 type arguments");
    call->generic_arguments[count] = record(type_id, HANDLE_TYPE);
    call->op = count + 1;
}
bool h_compiler_parse_generic_struct(int64_t start, int64_t width) {
    return find_generic_struct(bridge->program, compiler_span(start, width)) != NULL;
}
int64_t h_compiler_type_generic_arity(int64_t id) {
    Type *type = record(id, HANDLE_TYPE);
    int64_t count = 0;
    for (Type *param = type->generic_params; param; param = param->next) count++;
    return count;
}
void h_compiler_type_generic_params(int64_t id) {
    ((Type *)record(id, HANDLE_TYPE))->generic_params = bridge->program->generic_params;
}
int64_t h_compiler_generic_begin(int64_t base, int64_t start, int64_t width) {
    Type *pending = allocate(sizeof(*pending));
    pending->template = record(base, HANDLE_TYPE);
    pending->name = compiler_span(start, width);
    return handle(pending, HANDLE_TYPE);
}
void h_compiler_generic_arg(int64_t pending_id, int64_t argument) {
    Type *pending = record(pending_id, HANDLE_TYPE);
    if (pending->type_arg_count == 8)
        error(bridge->program, pending->name, "generic type supports at most 8 arguments");
    pending->type_args[pending->type_arg_count++] = record(argument, HANDLE_TYPE);
}
int64_t h_compiler_generic_end(int64_t pending_id) {
    Type *pending = record(pending_id, HANDLE_TYPE);
    Type *type = instantiate_generic_struct(bridge->program, pending->template,
                                            pending->type_args, pending->type_arg_count,
                                            pending->name);
    return handle(type, HANDLE_TYPE);
}

int64_t h_compiler_array_type(int64_t element, int64_t length, int64_t start, int64_t width) {
    Type *type = array_type(bridge->program, record(element, HANDLE_TYPE), length);
    if (!type->name.data) type->name = compiler_span(start, width);
    return handle(type, HANDLE_TYPE);
}

int64_t h_compiler_return_shape(int64_t start, int64_t width) {
    Type *shape = allocate(sizeof(*shape));
    shape->kind = T_TUPLE;
    shape->name = compiler_span(start, width);
    return handle(shape, HANDLE_TYPE);
}

void h_compiler_return_part(int64_t shape_id, int64_t part_id, int64_t start, int64_t width) {
    Type *shape = record(shape_id, HANDLE_TYPE);
    Type *part = record(part_id, HANDLE_TYPE);
    if (part->kind != T_TUPLE && part->kind != T_INT && part->kind != T_FLOAT && part->kind != T_BOOL)
        error(bridge->program, compiler_span(start, width), "multiple return leaves must be int, float, or bool");
    Field **tail = &shape->fields;
    while (*tail) tail = &(*tail)->next;
    *tail = allocate(sizeof(**tail));
    (*tail)->type = part;
}

bool h_compiler_type_is_void(int64_t id) {
    Type *type = record(id, HANDLE_TYPE);
    return type->kind == T_VOID;
}

bool h_compiler_parse_is_scoped(int64_t id) {
    return type_forbids_copy(record(id, HANDLE_TYPE));
}
bool h_compiler_parse_is_generic(int64_t id) {
    return ((Type *)record(id, HANDLE_TYPE))->kind == T_GENERIC;
}
bool h_compiler_parse_has_generic(int64_t id) {
    return type_has_generic(record(id, HANDLE_TYPE));
}
bool h_compiler_parse_is_open_array(int64_t id) {
    Type *type = record(id, HANDLE_TYPE);
    return type->kind == T_ARRAY && type->length == 0;
}

int64_t h_compiler_parse_tagged_type(int64_t element, int64_t failure, int64_t start, int64_t width) {
    Type *type = tagged_type(bridge->program, record(element, HANDLE_TYPE),
                             record(failure, HANDLE_TYPE), compiler_span(start, width));
    return handle(type, HANDLE_TYPE);
}

int64_t h_compiler_parse_buffer_type(bool owned, int64_t element) {
    Type *type = scoped_type(bridge->program, owned ? T_OWNED : T_VIEW, record(element, HANDLE_TYPE));
    return handle(type, HANDLE_TYPE);
}

bool h_compiler_type_declared(int64_t id) {
    Type *type = record(id, HANDLE_TYPE);
    return type->declared;
}

void h_compiler_declare_type(int64_t id, int64_t start, int64_t width) {
    Type *type = record(id, HANDLE_TYPE);
    type->declared = true;
    type->name = compiler_span(start, width);
}
void h_compiler_type_public(int64_t id, bool public) { ((Type *)record(id, HANDLE_TYPE))->public = public; }

void h_compiler_type_fields(int64_t id, int64_t first) {
    Type *type = record(id, HANDLE_TYPE);
    type->fields = record(first, HANDLE_FIELD);
    finalize_generic_struct_instances(bridge->program, type);
    bridge->program->generic_params = NULL;
}

bool h_compiler_has_field(int64_t first, int64_t start, int64_t width) {
    Span name = compiler_span(start, width);
    for (Field *field = record(first, HANDLE_FIELD); field; field = field->next)
        if (same(field->name, name)) return true;
    return false;
}

int64_t h_compiler_field(int64_t start, int64_t width, int64_t type) {
    Field *field = allocate(sizeof(*field));
    *field = (Field){.name = compiler_span(start, width), .type = record(type, HANDLE_TYPE)};
    return handle(field, HANDLE_FIELD);
}

void h_compiler_field_link(int64_t id, int64_t next) {
    Field *field = record(id, HANDLE_FIELD);
    field->next = record(next, HANDLE_FIELD);
}

void h_compiler_field_default(int64_t id, int64_t value) {
    Field *field = record(id, HANDLE_FIELD);
    field->default_value = record(value, HANDLE_NODE);
}

void h_compiler_field_lifetime(int64_t id, int64_t start, int64_t width) {
    Field *field = record(id, HANDLE_FIELD);
    field->lifetime_name = compiler_span(start, width);
}

void h_compiler_require_new_function(int64_t start, int64_t width) {
    require_new_function(bridge->program, compiler_span(start, width));
}

void h_compiler_import(int64_t start, int64_t width) {
    import_module(bridge->program, compiler_span(start, width));
}
void h_compiler_import_path(int64_t start, int64_t width) { import_path(bridge->program, compiler_span(start, width)); }
int64_t h_compiler_module_type(int64_t ms, int64_t mw, int64_t ns, int64_t nw) {
    return handle(module_type(bridge->program, compiler_span(ms, mw), compiler_span(ns, nw)), HANDLE_TYPE);
}

void h_compiler_function(int64_t start, int64_t width, int64_t params, int64_t result, int64_t lifetime, int64_t body, bool public) {
    Function *function = allocate(sizeof(*function));
    function->name = compiler_span(start, width);
    function->params = record(params, HANDLE_FIELD);
    function->result = result ? record(result, HANDLE_TYPE) : primitive(bridge->program, T_VOID);
    function->generic_params = bridge->program->generic_params;
    if (lifetime) function->result_lifetime_name = compiler_span(lifetime >> 32, lifetime & 0xffffffffu);
    function->body = record(body, HANDLE_NODE);
    function->public = public;
    function->module = module_for_source(bridge->program, bridge->source);
    *bridge->function_tail = function;
    bridge->function_tail = &function->next;
    bridge->program->generic_params = NULL;
}

void parse(Program *p, const Source *source) {
    if (bridge) h_fail("internal error: nested parser session");
    ParseBridge state = {.program = p, .source = source, .function_tail = &p->functions};
    while (*state.function_tail) state.function_tail = &(*state.function_tail)->next;

    size_t first = 0;
    h_buffer_push(&state.line_starts, &first, sizeof(first));
    for (size_t i = 1; i <= source->text.len; i++) {
        if (source->text.data[i - 1] == '\n') h_buffer_push(&state.line_starts, &i, sizeof(i));
    }
    bridge = &state;
    h_f_parse_source(source->text);
    bridge = NULL;
}
