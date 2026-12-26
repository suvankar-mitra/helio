#include "helio_rt.h"
#include "helio.h"

static bool digit(char ch) { return ch >= '0' && ch <= '9'; }
static bool letter(char ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
}

static char take(Program *p) {
    char ch = *p->cursor++;
    if (ch == '\n') {
        p->line++;
        p->col = 1;
    } else {
        p->col++;
    }
    return ch;
}

static void scan_string_part(Program *p, Span opener) {
    while (*p->cursor != '"') {
        char ch = *p->cursor;
        if (!ch || ch == '\n' || ch == '\r') error(p, opener, "unterminated string");
        if (ch == '$' && (p->cursor[1] == '{' || letter(p->cursor[1]))) return;
        if (ch == '\\') {
            Span escape = {p->cursor, 2, p->line, p->col, p->parsing};
            take(p);
            if (!*p->cursor || !strchr("\\\"nrt0$", *p->cursor))
                error(p, escape, "invalid string escape");
        }
        take(p);
    }
}

static Token lex(Program *p) {
    for (;;) {
        switch (*p->cursor) {
        case ' ': case '\t': case '\r': case '\n':
            take(p);
            continue;
        case '/':
            if (p->cursor[1] == '/') {
                while (*p->cursor && *p->cursor != '\n') take(p);
                continue;
            }
            if (p->cursor[1] == '*') {
                Span opener = {p->cursor, 2, p->line, p->col, p->parsing};
                take(p);
                take(p);
                while (*p->cursor != '*' || p->cursor[1] != '/') {
                    if (!*p->cursor) error(p, opener, "unterminated block comment");
                    take(p);
                }
                take(p);
                take(p);
                continue;
            }
            break;
        }
        break;
    }
    Span span = {p->cursor, 1, p->line, p->col, p->parsing};
    if (!*p->cursor) return (Token){END, span};
    char ch = take(p);
    int kind = (unsigned char)ch;
    if (letter(ch)) {
        static const struct { const char *word; int kind; } keywords[] = {
            {"val", VAL}, {"var", VAR}, {"func", FUNC}, {"struct", STRUCT},
            {"if", IF}, {"else", ELSE}, {"for", FOR}, {"in", IN},
            {"break", BREAK}, {"continue", CONTINUE}, {"return", RETURN},
            {"true", TRUE}, {"false", FALSE}, {"arena", ARENA}, {"match", MATCH}
        };
        while (letter(*p->cursor) || digit(*p->cursor)) take(p);
        span.len = (size_t)(p->cursor - span.data);
        for (size_t i = 0; i < sizeof(keywords) / sizeof(keywords[0]); i++)
            if (is(span, keywords[i].word)) return (Token){keywords[i].kind, span};
        kind = ID;
    } else if (digit(ch)) {
        kind = INTEGER;
        while (digit(*p->cursor)) take(p);
        if (*p->cursor == '.' && digit(p->cursor[1])) {
            kind = REAL;
            take(p);
            while (digit(*p->cursor)) take(p);
        }
        if (*p->cursor == 'e' || *p->cursor == 'E') {
            kind = REAL;
            take(p);
            if (*p->cursor == '+' || *p->cursor == '-') take(p);
            if (!digit(*p->cursor)) error(p, span, "expected exponent digits");
            while (digit(*p->cursor)) take(p);
        }
    } else if (ch == '"') {
        scan_string_part(p, span);
        kind = *p->cursor == '"' ? STRING : STRING_PART;
        if (kind == STRING) take(p);
    } else {
        static const struct { char first, second; int kind; } pairs[] = {
            {'-', '>', ARROW}, {'.', '.', RANGE}, {'=', '=', EQ}, {'!', '=', NE},
            {'<', '=', LE}, {'>', '=', GE}, {'&', '&', AND}, {'|', '|', OR},
            {'+', '=', ADD_EQ}, {'-', '=', SUB_EQ}, {'<', '<', SHL}, {'>', '>', SHR}
        };
        for (size_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); i++) {
            if (ch == pairs[i].first && *p->cursor == pairs[i].second) {
                take(p);
                return (Token){pairs[i].kind, {span.data, 2, span.line, span.col, span.source}};
            }
        }
        if (!strchr("(){}[]:;,.?+-*/%!=<>&|^~", ch)) error(p, span, "unexpected character");
    }
    span.len = (size_t)(p->cursor - span.data);
    return (Token){kind, span};
}

static bool at(Program *p, int kind) { return p->current.kind == kind; }

static Token advance(Program *p) {
    p->previous = p->current;
    p->current = lex(p);
    return p->previous;
}

static bool accept(Program *p, int kind) {
    if (!at(p, kind)) return false;
    advance(p);
    return true;
}

static Span expect(Program *p, int kind) {
    if (!at(p, kind)) error(p, p->current.span, "expected %s", spelling(kind));
    return advance(p).span;
}

static void enter(Program *p) {
    if (++p->depth > 256) error(p, p->current.span, "source nesting exceeds 256 levels");
}

static uint64_t integer(Program *p, Span span, uint64_t limit) {
    uint64_t value = 0;
    for (size_t i = 0; i < span.len; i++) {
        unsigned next = (unsigned)(span.data[i] - '0');
        if (value > (limit - next) / 10) error(p, span, "integer literal out of range");
        value = value * 10 + next;
    }
    return value;
}

static Type *parse_type(Program *p);

static Type *return_type(Program *p) {
    if (!at(p, '(')) {
        Span site = p->current.span;
        Type *leaf = parse_type(p);
        if (leaf->kind != T_INT && leaf->kind != T_FLOAT && leaf->kind != T_BOOL)
            error(p, site, "multiple return leaves must be int, float, or bool");
        return leaf;
    }
    enter(p);
    Span opener = expect(p, '(');
    Type *shape = allocate(sizeof(*shape));
    shape->kind = T_TUPLE; shape->name = opener;
    Field **tail = &shape->fields;
    unsigned count = 0;
    do {
        Type *part = return_type(p);
        Field *field = allocate(sizeof(*field));
        field->type = part;
        *tail = field; tail = &field->next;
        count++;
    } while (accept(p, ','));
    if (count < 2) error(p, opener, "return shape needs at least two elements");
    expect(p, ')');
    p->depth--;
    return shape;
}

static void generic_parameters(Program *p) {
    bool optional = false;
    do {
        Type *param = declare_generic_type(p, expect(p, ID));
        if (accept(p, '=')) {
            optional = true;
            param->default_type = parse_type(p);
            if (type_has_generic(param->default_type))
                error(p, param->name, "type parameter default must be concrete");
            if (!generic_value_type(param->default_type, 0))
                error(p, param->name, "type parameter default must be an unscoped value type");
        } else if (optional) error(p, param->name, "required type parameter follows a default");
    } while (accept(p, ','));
    expect(p, ']');
}

static Type *parse_named_type_suffix(Program *p, Span name) {
    Type *base = named_type(p, name);
    if (!base->generic_params) return base;
    expect(p, '[');
    Type *arguments[8];
    unsigned count = 0;
    while (!at(p, ']')) {
        if (count == 8) error(p, p->current.span, "generic type supports at most 8 arguments");
        arguments[count++] = parse_type(p);
        if (!accept(p, ',')) break;
    }
    expect(p, ']');
    return instantiate_generic_struct(p, base, arguments, count, name);
}

static Type *parse_type(Program *p) {
    if (!accept(p, '[')) {
        Span name;
        if (at(p, ARENA)) { name = p->current.span; advance(p); }
        else name = expect(p, ID);
        bool owned = is(name, "owned");
        bool option = is(name, "option"), result = is(name, "result");
        if (!owned && !is(name, "view") && !option && !result)
            return parse_named_type_suffix(p, name);
        if (!accept(p, '[')) return named_type(p, name);
        enter(p);
        Type *element = parse_type(p), *failure = NULL;
        if (result) {
            expect(p, ',');
            failure = parse_type(p);
        }
        if (option || result) {
            if (element->kind == T_VOID || (failure && failure->kind == T_VOID))
                error(p, name, "tagged payload cannot be void");
        } else if (element->kind == T_VOID || type_forbids_copy(element)) {
            error(p, name, "buffer element must be a value type");
        }
        if (!option && !result && type_has_generic(element))
            error(p, name, "generic scoped handles are not supported yet");
        expect(p, ']');
        p->depth--;
        if (option || result) return tagged_type(p, element, failure, name);
        return scoped_type(p, owned ? T_OWNED : T_VIEW, element);
    }
    Span opener = p->previous.span;
    enter(p);
    Type *element = parse_type(p);
    if (element->kind == T_VOID) error(p, opener, "array element cannot be void");
    if (type_forbids_copy(element)) error(p, opener, "array element cannot be a scoped value");
    /* A missing length denotes a parameter-only specialization slot. */
    if (accept(p, ']')) {
        p->depth--;
        Type *type = array_type(p, element, 0);
        if (!type->name.data) type->name = opener;
        return type;
    }
    expect(p, ';');
    Span length_span = expect(p, INTEGER);
    int64_t length = (int64_t)integer(p, length_span, INT64_MAX);
    if (!length || length > INT32_MAX) error(p, length_span, "array length must be in 1..2147483647");
    expect(p, ']');
    p->depth--;
    Type *type = array_type(p, element, length);
    if (!type->name.data) type->name = opener;
    return type;
}

static Node *node(NodeKind kind, Span span) {
    Node *result = allocate(sizeof(*result));
    *result = (Node){.kind = kind, .span = span};
    return result;
}

static Node *expression(Program *p, int minimum);
static Node *block(Program *p);

static Node *conditional(Program *p, Span span) {
    Node *result = node(N_IF_EXPR, span);
    enter(p);
    result->a = expression(p, 1);
    result->b = block(p);
    if (accept(p, ELSE)) {
        if (accept(p, IF)) result->c = conditional(p, p->previous.span);
        else result->c = block(p);
    }
    p->depth--;
    return result;
}

static Node *arguments(Program *p, int closing, bool named) {
    Node *first = NULL;
    Node **tail = &first;
    while (!at(p, closing)) {
        Program look = *p;
        bool named_arg = closing == ')' && at(p, ID) && lex(&look).kind == ':';
        if (named || named_arg) {
            Span name = expect(p, ID);
            *tail = node(named_arg ? N_NAMED_ARG : N_INIT, name);
            expect(p, ':');
            (*tail)->a = expression(p, 1);
        } else {
            *tail = expression(p, 1);
        }
        tail = &(*tail)->next;
        if (!accept(p, ',')) break;
    }
    expect(p, closing);
    return first;
}

static Node *interpolation(Program *p) {
    Span opener = p->current.span;
    opener.len = 1;
    Node *result = node(N_INTERPOLATION, opener);
    Node **tail = &result->a;
    Span part = {opener.data + 1, 0, opener.line, opener.col + 1, opener.source};
    for (;;) {
        part.len = (size_t)(p->cursor - part.data);
        if (part.len) {
            *tail = node(N_TEXT, part);
            tail = &(*tail)->next;
        }
        if (*p->cursor == '"') break;
        take(p);
        if (*p->cursor == '{') {
            take(p);
            p->current = lex(p);
            *tail = expression(p, 1);
            if (!at(p, '}')) error(p, p->current.span, "expected }");
        } else {
            Token name = lex(p);
            if (name.kind != ID) error(p, name.span, "expected identifier");
            *tail = node(N_NAME, name.span);
        }
        tail = &(*tail)->next;
        part = (Span){p->cursor, 0, p->line, p->col, p->parsing};
        scan_string_part(p, opener);
    }
    take(p);
    p->current = lex(p);
    return result;
}

static bool starts_struct_literal(Program *p) {
    if (!at(p, '{')) return false;
    Program look = *p;
    return lex(&look).kind == ID && lex(&look).kind == ':';
}

static Node *tag_constructor(Program *p) {
    Type *type = parse_type(p);
    expect(p, '.');
    Node *result = node(N_TAG, expect(p, ID));
    result->annotation = type;
    expect(p, '(');
    if (!at(p, ')')) result->a = expression(p, 1);
    expect(p, ')');
    return result;
}

static Node *match_expression(Program *p, Span span) {
    Node *result = node(N_MATCH_EXPR, span);
    result->a = expression(p, 1);
    expect(p, '{');
    Node **tail = &result->b;
    while (!at(p, '}')) {
        Node *arm = node(N_ARM, expect(p, ID));
        if (accept(p, '(')) {
            arm->name = expect(p, ID);
            expect(p, ')');
        }
        arm->a = block(p);
        *tail = arm;
        tail = &arm->next;
    }
    expect(p, '}');
    return result;
}

static Node *prefix(Program *p) {
    if (at(p, STRING_PART)) return interpolation(p);
    if (at(p, '}')) error(p, p->current.span, "expected expression");
    Token token = advance(p);
    Node *result;
    switch (token.kind) {
    case INTEGER:
        integer(p, token.span, INT64_MAX);
        return node(N_INT, token.span);
    case REAL:
        if (!valid_float(token.span)) error(p, token.span, "float literal out of range");
        return node(N_REAL, token.span);
    case STRING: return node(N_STRING, token.span);
    case TRUE: case FALSE:
        result = node(N_BOOL, token.span);
        result->op = token.kind;
        return result;
    case ID:
        if (is(token.span, "tag") && at(p, ID)) return tag_constructor(p);
        if (at(p, '[') && find_generic_struct(p, token.span)) {
            Type *type = parse_named_type_suffix(p, token.span);
            expect(p, '{');
            result = node(N_STRUCT, token.span);
            result->annotation = type;
            result->a = arguments(p, '}', true);
            return result;
        }
        if (starts_struct_literal(p)) {
            advance(p);
            result = node(N_STRUCT, token.span);
            result->annotation = named_type(p, token.span);
            if (result->annotation->generic_params)
                error(p, token.span, "generic struct requires type arguments");
            result->a = arguments(p, '}', true);
        } else {
            result = node(N_NAME, token.span);
        }
        return result;
    case '(':
        result = expression(p, 1);
        expect(p, ')');
        return result;
    case '[':
        result = node(N_ARRAY, token.span);
        result->a = arguments(p, ']', false);
        return result;
    case IF:
        return conditional(p, token.span);
    case MATCH:
        return match_expression(p, token.span);
    case '-':
        if (at(p, INTEGER) &&
            integer(p, p->current.span, (uint64_t)INT64_MAX + 1) == (uint64_t)INT64_MAX + 1) {
            result = node(N_INT, advance(p).span);
            result->op = '-';
            return result;
        }
        /* fall through */
    case '!': case '+': case '~':
        result = node(N_UNARY, token.span);
        result->op = token.kind;
        result->a = expression(p, 8);
        return result;
    default:
        error(p, token.span, "expected expression");
        return NULL;
    }
}

static int precedence(int kind) {
    switch (kind) {
    case '=': case ADD_EQ: case SUB_EQ: return 1;
    case OR: return 2;
    case AND: return 3;
    case '|': return 4;
    case '^': return 5;
    case '&': return 6;
    case EQ: case NE: return 7;
    case '<': case '>': case LE: case GE: return 8;
    case SHL: case SHR: return 9;
    case '+': case '-': return 10;
    case '*': case '/': case '%': return 11;
    case '(': case '[': case '.': case '?': return 13;
    default: return 0;
    }
}

static bool bracket_call(Program *p) {
    Program look = *p;
    unsigned depth = 1;
    for (unsigned steps = 0; steps < 256 && look.current.kind != END; steps++) {
        if (look.current.kind == '[') depth++;
        else if (look.current.kind == ']' && --depth == 0) {
            advance(&look);
            return look.current.kind == '(';
        }
        advance(&look);
    }
    return false;
}

static Node *expression(Program *p, int minimum) {
    enter(p);
    Node *left = prefix(p);
    unsigned chain = 0;
    while (precedence(p->current.kind) >= minimum) {
        if (++chain > 256) error(p, p->current.span, "expression chain exceeds 256 operators");
        Token op = advance(p);
        int binding = precedence(op.kind);
        Node *result;
        switch (op.kind) {
        case '(':
            if (left->kind != N_NAME) error(p, op.span, "expected function name");
            result = node(N_CALL, left->span);
            result->a = arguments(p, ')', false);
            break;
        case '[':
            if (left->kind == N_NAME && bracket_call(p)) {
                    result = node(N_CALL, left->span);
                    while (!at(p, ']')) {
                        if (result->op == 8) error(p, p->current.span, "generic function supports at most 8 type arguments");
                        result->generic_arguments[result->op++] = parse_type(p);
                        if (!accept(p, ',')) break;
                    }
                    expect(p, ']');
                    expect(p, '(');
                    result->a = arguments(p, ')', false);
                    break;
            }
            result = node(N_INDEX, op.span);
            result->a = left;
            result->b = expression(p, 1);
            expect(p, ']');
            break;
        case '.': {
            Span member = expect(p, ID);
            if (left->kind == N_NAME && (is(left->span, "int") || is(left->span, "float")) &&
                (is(member, "max_value") || is(member, "min_value"))) {
                result = node(is(left->span, "int") ? N_INT : N_REAL, member);
                result->op = is(member, "min_value") ? '-' : '+';
                left = result;
                continue;
            } else if (is(member, "parse_int") || is(member, "parse_float")) {
                if (accept(p, '(')) expect(p, ')');
                result = node(N_CALL, member);
            } else result = node(N_FIELD, member);
            result->a = left;
            break;
        }
        case '?':
            result = node(N_TRY, op.span);
            result->a = left;
            if (accept(p, ELSE)) {
                expect(p, RETURN);
                result->b = expression(p, 1);
            }
            break;
        default:
            result = node(binding == 1 ? N_ASSIGN : N_BINARY, op.span);
            result->a = left;
            result->b = expression(p, binding == 1 ? 1 : binding + 1);
            result->op = op.kind;
            break;
        }
        left = result;
    }
    p->depth--;
    return left;
}

/* Tuple nodes are syntax trees. They never become Helio value types. */
static Node *tuple_pattern(Program *p) {
    enter(p);
    Span opener = expect(p, '(');
    Node *group = node(N_TUPLE, opener);
    Node **tail = &group->a;
    unsigned count = 0;
    do {
        if (at(p, '(')) *tail = tuple_pattern(p);
        else *tail = node(N_NAME, expect(p, ID));
        tail = &(*tail)->next;
        count++;
    } while (accept(p, ','));
    if (count < 2) error(p, opener, "tuple pattern needs at least two elements");
    expect(p, ')');
    p->depth--;
    return group;
}

static bool starts_tuple_rhs(Program *p) {
    Program look = *p;
    int depth = 0;
    do {
        int kind = look.current.kind;
        if (kind == '(') depth++;
        else if (kind == ')') depth--;
        else if (kind == ',' && depth == 1) return true;
        if (depth == 0) return false;
        advance(&look);
    } while (look.current.kind != END);
    return false;
}

static Node *tuple_rhs(Program *p) {
    enter(p);
    Span opener = expect(p, '(');
    Node *group = node(N_TUPLE, opener);
    Node **tail = &group->a;
    unsigned count = 0;
    do {
        *tail = at(p, '(') && starts_tuple_rhs(p) ? tuple_rhs(p) : expression(p, 1);
        tail = &(*tail)->next;
        count++;
    } while (accept(p, ','));
    if (count < 2) error(p, opener, "tuple literal needs at least two elements");
    expect(p, ')');
    p->depth--;
    return group;
}

static bool starts_tuple_assignment(Program *p) {
    Program look = *p;
    int depth = 0;
    do {
        int kind = look.current.kind;
        if (kind == '(') depth++;
        else if (kind == ')') depth--;
        else if (kind != ID && kind != ',') return false;
        if (depth < 0) return false;
        advance(&look);
    } while (depth && look.current.kind != END);
    return depth == 0 && look.current.kind == '=';
}

static Node *statement(Program *p) {
    Token start = p->current;
    Node *result;
    switch (start.kind) {
    case '{':
        return block(p);
    case ARENA:
        advance(p);
        result = node(N_ARENA, expect(p, ID));
        if (accept(p, IN)) result->b = node(N_NAME, expect(p, ID));
        result->a = block(p);
        return result;
    case VAL: case VAR:
        advance(p);
        if (at(p, '(')) {
            result = node(N_DESTRUCT, start.span);
            result->a = tuple_pattern(p);
            result->mutable = start.kind == VAR;
            expect(p, '=');
            result->b = at(p, '(') && starts_tuple_rhs(p) ? tuple_rhs(p) : expression(p, 1);
            break;
        }
        result = node(N_BIND, expect(p, ID));
        result->mutable = start.kind == VAR;
        if (accept(p, ':')) {
            result->annotation = parse_type(p);
            if (result->annotation->kind == T_ARRAY && result->annotation->length == 0)
                error(p, result->span, "length-independent arrays are only allowed in function parameters");
        }
        expect(p, '=');
        result->a = expression(p, 1);
        break;
    case FOR: {
        advance(p);
        Program look = *p;
        if (at(p, ID) && lex(&look).kind == IN) {
            result = node(N_RANGE, start.span);
            result->name = expect(p, ID);
            expect(p, IN);
            result->a = expression(p, 1);
            expect(p, RANGE);
            result->b = expression(p, 1);
            result->c = block(p);
        } else {
            result = node(N_LOOP, start.span);
            result->a = expression(p, 1);
            result->c = block(p);
        }
        return result;
    }
    case BREAK: case CONTINUE:
        advance(p);
        result = node(start.kind == BREAK ? N_BREAK : N_CONTINUE, start.span);
        break;
    case RETURN:
        advance(p);
        result = node(N_RETURN, start.span);
        if (!at(p, ';') && !at(p, '}'))
            result->a = at(p, '(') && starts_tuple_rhs(p) ? tuple_rhs(p) : expression(p, 1);
        break;
    case '(':
        if (!starts_tuple_assignment(p)) return NULL;
        result = node(N_DESTRUCT, start.span);
        result->a = tuple_pattern(p);
        result->op = '=';
        expect(p, '=');
        result->b = at(p, '(') && starts_tuple_rhs(p) ? tuple_rhs(p) : expression(p, 1);
        break;
    default:
        return NULL;
    }
    expect(p, ';');
    return result;
}

static Node *block(Program *p) {
    enter(p);
    Node *result = node(N_BLOCK, expect(p, '{'));
    Node **tail = &result->a;
    while (!at(p, '}')) {
        if (at(p, END)) error(p, p->current.span, "expected }");
        Node *item = statement(p);
        if (!item) {
            Node *value = expression(p, 1);
            bool branch = value->kind == N_IF_EXPR || value->kind == N_MATCH_EXPR;
            if (branch && !at(p, ';')) {
                value->kind = value->kind == N_MATCH_EXPR ? N_MATCH_STMT : N_IF_STMT;
                item = value;
            } else {
                expect(p, ';');
                if (at(p, '}') && !(value->kind == N_IF_EXPR && !value->c)) {
                    result->b = value;
                    break;
                }
                item = node(N_EXPR, value->span);
                item->a = value;
            }
        }
        *tail = item;
        tail = &item->next;
    }
    expect(p, '}');
    p->depth--;
    return result;
}

static Field *fields(Program *p, int closing, bool structure) {
    Field *first = NULL;
    Field **tail = &first;
    while (!at(p, closing)) {
        Span name = expect(p, ID);
        for (Field *field = first; field; field = field->next)
            if (same(field->name, name)) error(p, name, "duplicate %s", structure ? "field" : "parameter");
        expect(p, ':');
        Type *type = parse_type(p);
        if (type->kind == T_VOID) error(p, name, "%s cannot be void", structure ? "field" : "parameter");
        if (structure && type->kind == T_ARRAY && type->length == 0)
            error(p, name, "length-independent arrays are only allowed in function parameters");
        Field *field = allocate(sizeof(*field));
        *field = (Field){.name = name, .type = type};
        if (structure && accept(p, IN)) field->lifetime_name = expect(p, ID);
        if (!structure && accept(p, '=')) field->default_value = expression(p, 1);
        if (field->default_value && type_has_generic(type))
            error(p, name, "generic parameters cannot have defaults");
        *tail = field;
        tail = &field->next;
        if (!accept(p, ',') && !(structure && accept(p, ';'))) break;
    }
    expect(p, closing);
    return first;
}

void parse(Program *p, const Source *source) {
    p->parsing = source;
    p->cursor = source->text.data;
    p->line = p->col = 1;
    p->current = lex(p);
    while (at(p, ID) && is(p->current.span, "import")) {
        advance(p);
        Span module = expect(p, ID);
        expect(p, ';');
        import_module(p, module);
    }
    Function **tail = &p->functions;
    while (*tail) tail = &(*tail)->next;
    while (!at(p, END)) {
        if (accept(p, STRUCT)) {
            Span name = expect(p, ID);
            Type *type = named_type(p, name);
            if (type->declared) error(p, name, "duplicate type");
            type->declared = true;
            type->name = name;
            if (accept(p, '[')) {
                generic_parameters(p);
                type->generic_params = p->generic_params;
            }
            expect(p, '{');
            type->fields = fields(p, '}', true);
            if (!type->fields) error(p, name, "struct must have at least one field");
            finalize_generic_struct_instances(p, type);
            p->generic_params = NULL;
        } else if (accept(p, FUNC)) {
            Span name = expect(p, ID);
            require_new_function(p, name);
            Function *function = allocate(sizeof(*function));
            function->name = name;
            if (accept(p, '[')) {
                generic_parameters(p);
                function->generic_params = p->generic_params;
            }
            expect(p, '(');
            function->params = fields(p, ')', false);
            function->result = accept(p, ARROW) ? (at(p, '(') ? return_type(p) : parse_type(p)) : primitive(p, T_VOID);
            if (function->result->kind == T_ARRAY && function->result->length == 0)
                error(p, function->name, "length-independent arrays are only allowed in function parameters");
            if (accept(p, IN)) function->result_lifetime_name = expect(p, ID);
            function->body = block(p);
            p->generic_params = NULL;
            *tail = function;
            tail = &function->next;
        } else {
            error(p, p->current.span, "expected func or struct declaration");
        }
    }
}
