#ifndef HELIO_SEED_H
#define HELIO_SEED_H

#include "helio_rt.h"

typedef struct {
    const char *path;
    HString text;
} Source;

typedef struct {
    const char *data;
    size_t len;
    int line, col;
    const Source *source;
} Span;

enum {
    END = 256, ID, INTEGER, REAL, STRING,
    VAL, VAR, FUNC, STRUCT, IF, ELSE, FOR, IN, BREAK, CONTINUE, RETURN,
    TRUE, FALSE, ARROW, RANGE, EQ, NE, LE, GE, AND, OR, ADD_EQ, SUB_EQ, STRING_PART, ARENA, MATCH,
    SHL, SHR
};

typedef struct { int kind; Span span; } Token;

typedef enum {
    T_VOID, T_INT, T_FLOAT, T_BOOL, T_STRING, T_ARRAY, T_STRUCT, T_ARENA, T_OWNED, T_VIEW, T_OPTION, T_RESULT, T_OWNER, T_GENERIC, T_TUPLE
} TypeKind;
typedef struct Type Type;
typedef struct Field Field;
typedef struct Node Node;
typedef struct Module Module;
typedef struct Import Import;
struct Module { Source source; char *path; char *alias; int state; Module *next; };
struct Import { const Source *owner; Span path; Module *module; Import *next; };
struct Type {
    TypeKind kind;
    unsigned id;
    Span name;
    Type *element, *failure;
    int64_t length;
    Field *fields, *owner_field;
    Type *generic_params, *template;
    Type *default_type;
    Type *type_args[8];
    unsigned type_arg_count;
    Type *next;
    int order;
    bool declared, scoped_payload, owned_payload, contains_text, contains_resource;
    bool public;
    Module *module;
#ifdef HELIO_HOSTED
    int64_t check_handle;
#endif
};
struct Field {
    unsigned text_use;
    Span name;
    Type *type;
    Field *next;
    Node *default_value;
    size_t param_index;
    /* Arena parameter or owner field associated with this handle. */
    Span lifetime_name;
    Field *lifetime;
#ifdef HELIO_HOSTED
    int64_t check_handle;
#endif
};

typedef enum {
    N_BLOCK, N_BIND, N_EXPR, N_IF_STMT, N_LOOP, N_RANGE, N_BREAK, N_CONTINUE, N_RETURN,
    N_INT, N_REAL, N_STRING, N_BOOL, N_NAME, N_CALL, N_IF_EXPR,
    N_UNARY, N_BINARY, N_ASSIGN, N_INDEX, N_FIELD, N_ARRAY, N_STRUCT, N_INIT,
    N_TEXT, N_INTERPOLATION, N_NAMED_ARG, N_ARENA, N_TAG, N_MATCH_EXPR, N_MATCH_STMT, N_ARM, N_TRY,
    N_TUPLE, N_DESTRUCT
} NodeKind;
typedef struct Symbol Symbol;
typedef struct Function Function;
/* Allocation policy is separate from checked source-level provenance. */
typedef enum { STORAGE_PROCESS, STORAGE_EXPLICIT, STORAGE_FUNCTION, STORAGE_ITERATION, STORAGE_RESULT } StoragePlacement;
typedef struct {
    unsigned flags;
    unsigned depth; /* 0 is the function, 1 is its outermost loop. */
} TextDemand;
typedef enum { COLLECTION_NONE, COLLECTION_EXPLICIT, COLLECTION_AUTOMATIC, COLLECTION_FRESH_CALL } CollectionForm;
typedef struct Producer {
    Node *source;
    struct Producer *next;
} Producer;
typedef struct {
    Producer *sources;
    struct Flow *uses;
    unsigned loop_depth;
    bool binding;
} Origin;
struct Node {
    NodeKind kind;
    Span span;
    Node *a, *b, *c, *next, *parent;
    Type *type, *annotation;
    Type *generic_arguments[8];
    Symbol *symbol;
    Function *function;
    Node **arguments;
    Field *parameter;
    Span name;
    int op;
    int64_t origin_depth;
    Symbol *arena;
    CollectionForm collection_form;
    Origin origin;
    StoragePlacement placement;
    Node *storage_iteration;
    bool copy_element, store_element, needs_storage_arena, copy_result, deferred_escape;
    bool mutable, stops;
#ifdef HELIO_HOSTED
    int64_t check_handle;
#endif
};
struct Symbol {
    Origin origin;
    TextDemand text_use;
    Span name;
    Type *type;
    bool mutable;
    unsigned id;
    Symbol *next;
    int64_t scope_depth, origin_depth;
    Symbol *arena;
    bool moved;
    Symbol *borrow_source;
#ifdef HELIO_HOSTED
    int64_t check_handle;
#endif
};
struct Function {
    Span name;
    bool needs_storage_arena, result_arena;
    bool fresh_result, fresh_proven;
    Producer *return_sources;
    bool planning_storage, storage_planned;
    Type *result;
    Type *generic_params;
    Type *generic_arguments[8];
    Field *params;
    size_t param_count;
    Symbol *symbols;
    Node *body;
    const char *native;
    bool math_private;
    bool public;
    Module *module;
    /* The parameter named by a scoped result's `in` clause. */
    Span result_lifetime_name;
    Field *result_lifetime;
    /* A template has one or more `[T]` parameters.  Its concrete copies are
       produced by the checker before C emission. */
    Function *template;
    unsigned specialization_id;
    Function *next;
};

typedef HBuffer Buffer;

static inline bool is_specialization_template(Function *function) {
    if (function->generic_params) return true;
    for (Field *param = function->params; param; param = param->next)
        if (param->type->kind == T_ARRAY && param->type->length == 0) return true;
    return false;
}

#ifdef HELIO_HOSTED
typedef enum { HANDLE_NODE, HANDLE_TYPE, HANDLE_FIELD, HANDLE_FUNCTION, HANDLE_SYMBOL, HANDLE_SPAN } HandleKind;
int64_t host_handle(HBuffer *handles, void *record, HandleKind kind);
void *host_record(const HBuffer *handles, int64_t id, HandleKind kind);
const char *node_kind_name(NodeKind kind);
#endif

typedef struct {
    Source input, math;
    Module *modules;
    Import *imports;
    Span math_import;
    const Source *parsing;
    const char *cursor;
    int line, col;
    Token current, previous;
    Type primitives[5], arena_type, owner_type, *buffer_type, *types;
    Function *functions, *entry;
    Type *generic_params;
    unsigned type_id, symbol_id, temp_id;
    int order, depth;
    bool internal;
#ifdef HELIO_HOSTED
    HBuffer check_handles;
#endif
} Program;

void *allocate(size_t len);
char *format(const char *pattern, ...);
void append(Buffer *buffer, const char *pattern, ...);
bool same(Span lhs, Span rhs);
bool is(Span span, const char *name);
Span whole(Program *program);
char *diagnostic(Program *program, Span span, const char *message);
void error(Program *program, Span span, const char *pattern, ...);
const char *spelling(int kind);
Type *primitive(Program *program, TypeKind kind);
Type *array_type(Program *program, Type *element, int64_t length);
Type *scoped_type(Program *program, TypeKind kind, Type *element);
Type *tagged_type(Program *program, Type *element, Type *failure, Span span);
bool type_is_scoped(const Type *type);
bool type_forbids_copy(const Type *type);
bool type_is_move_only(const Type *type);
Field *find_field(Type *type, Span name);
Function *find_function(Program *program, Span name);
void install_builtins(Program *program);
void install_math_builtins(Program *program);
void import_module(Program *program, Span name);
void import_path(Program *program, Span path);
void load_import_module(Program *program, Import *entry);
Module *module_for_source(Program *program, const Source *source);
Module *find_module(Program *program, Span name);
Type *module_type(Program *program, Span module, Span name);
void require_new_function(Program *program, Span name);
const char *math_constant(Program *program, Span name);
void parse(Program *program, const Source *source);
void init_program(Program *program);
Type *named_type(Program *program, Span name);
Type *declare_generic_type(Program *program, Span name);
bool type_has_generic(Type *type);
bool type_uses_generic(Type *type, Type *parameter);
Type *specialize_type(Program *program, Type *type, Type **arguments);
bool generic_value_type(Type *type, unsigned depth);
Type *instantiate_generic_struct(Program *program, Type *base, Type **arguments,
                                  unsigned count, Span site);
Type *find_generic_struct(Program *program, Span name);
void finalize_generic_struct_instances(Program *program, Type *base);
bool valid_float(Span span);
void check(Program *program);
void generate(Program *program, Buffer *output);

#endif
