#include "helio_host.h"
#include "helio.h"

// A bridge for the hosted frontend. The seed grammar is linked only into Stage 0.
typedef enum { HANDLE_NODE, HANDLE_TYPE, HANDLE_FIELD } HandleKind;

typedef struct {
    void *record;
    HandleKind kind;
} Handle;

typedef struct {
    Program *program;
    HBuffer line_starts, handles;
    Function **function_tail;
    int64_t slots[4];
} ParseBridge;

static ParseBridge *bridge;

void h_f_parse_source(HString source);

static Span compiler_span(int64_t start, int64_t width) {
    Program *p = bridge->program;
    if (start < 0 || (uint64_t)start > p->source_len || width < 0 ||
        (uint64_t)width > p->source_len - (size_t)start + 1)
        h_fail("internal error: invalid source span");

    size_t low = 0, high = bridge->line_starts.len / sizeof(size_t);
    const size_t *offsets = (const size_t *)bridge->line_starts.data;
    while (high - low > 1) {
        size_t mid = low + (high - low) / 2;
        if (offsets[mid] <= (uint64_t)start) low = mid;
        else high = mid;
    }
    return (Span){p->source + start, (size_t)width,
                  (int)(low + 1), (int)((size_t)start - offsets[low] + 1)};
}

static int64_t handle(void *record, HandleKind kind) {
    Handle entry = {record, kind};
    h_buffer_push(&bridge->handles, &entry, sizeof(entry));
    return (int64_t)(bridge->handles.len / sizeof(entry));
}

static void *record(int64_t id, HandleKind kind) {
    if (id == 0) return NULL;
    size_t count = bridge->handles.len / sizeof(Handle);
    if (id < 0 || (uint64_t)id > count) h_fail("internal error: invalid parser handle");
    const Handle *entries = (const Handle *)bridge->handles.data;
    const Handle *entry = &entries[id - 1];
    if (entry->kind != kind) h_fail("internal error: wrong parser handle type");
    return entry->record;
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
    static const char *const tags[] = {
        [N_BLOCK] = "block", [N_BIND] = "bind", [N_EXPR] = "expr",
        [N_IF_STMT] = "if_stmt", [N_LOOP] = "loop", [N_RANGE] = "range",
        [N_BREAK] = "break", [N_CONTINUE] = "continue", [N_RETURN] = "return",
        [N_INT] = "int", [N_REAL] = "real", [N_STRING] = "string", [N_BOOL] = "bool",
        [N_NAME] = "name", [N_CALL] = "call", [N_IF_EXPR] = "if_expr",
        [N_UNARY] = "unary", [N_BINARY] = "binary", [N_ASSIGN] = "assign",
        [N_INDEX] = "index", [N_FIELD] = "field", [N_ARRAY] = "array",
        [N_STRUCT] = "struct", [N_INIT] = "init"
    };
    Span name = {tag.data, tag.len, 0, 0};
    for (size_t i = 0; i < sizeof(tags) / sizeof(tags[0]); i++) {
        if (tags[i] && is(name, tags[i])) {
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

void h_compiler_if_statement(int64_t id) {
    Node *node = record(id, HANDLE_NODE);
    node->kind = N_IF_STMT;
}

int64_t h_compiler_named_type(int64_t start, int64_t width) {
    return handle(named_type(bridge->program, compiler_span(start, width)), HANDLE_TYPE);
}

int64_t h_compiler_array_type(int64_t element, int64_t length, int64_t start, int64_t width) {
    Type *type = array_type(bridge->program, record(element, HANDLE_TYPE), length);
    if (!type->name.data) type->name = compiler_span(start, width);
    return handle(type, HANDLE_TYPE);
}

bool h_compiler_type_is_void(int64_t id) {
    Type *type = record(id, HANDLE_TYPE);
    return type->kind == T_VOID;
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

void h_compiler_type_fields(int64_t id, int64_t first) {
    Type *type = record(id, HANDLE_TYPE);
    type->fields = record(first, HANDLE_FIELD);
}

bool h_compiler_has_field(int64_t first, int64_t start, int64_t width) {
    Span name = compiler_span(start, width);
    for (Field *field = record(first, HANDLE_FIELD); field; field = field->next)
        if (same(field->name, name)) return true;
    return false;
}

int64_t h_compiler_field(int64_t start, int64_t width, int64_t type) {
    Field *field = allocate(sizeof(*field));
    *field = (Field){compiler_span(start, width), record(type, HANDLE_TYPE), NULL};
    return handle(field, HANDLE_FIELD);
}

void h_compiler_field_link(int64_t id, int64_t next) {
    Field *field = record(id, HANDLE_FIELD);
    field->next = record(next, HANDLE_FIELD);
}

bool h_compiler_has_function(int64_t start, int64_t width) {
    return find_function(bridge->program, compiler_span(start, width)) != NULL;
}

void h_compiler_function(int64_t start, int64_t width, int64_t params, int64_t result, int64_t body) {
    Function *function = allocate(sizeof(*function));
    function->name = compiler_span(start, width);
    function->params = record(params, HANDLE_FIELD);
    function->result = result ? record(result, HANDLE_TYPE) : primitive(bridge->program, T_VOID);
    function->body = record(body, HANDLE_NODE);
    *bridge->function_tail = function;
    bridge->function_tail = &function->next;
}

void parse(Program *p) {
    if (bridge) h_fail("internal error: nested parser session");
    init_program(p);
    ParseBridge state = {.program = p, .function_tail = &p->functions};
    while (*state.function_tail) state.function_tail = &(*state.function_tail)->next;

    size_t first = 0;
    h_buffer_push(&state.line_starts, &first, sizeof(first));
    for (size_t i = 1; i <= p->source_len; i++) {
        if (p->source[i - 1] == '\n') h_buffer_push(&state.line_starts, &i, sizeof(i));
    }
    bridge = &state;
    h_f_parse_source(h_string(p->source, p->source_len));
    bridge = NULL;
}
