# Syntax-only tuple destructuring and multiple returns

Status: **primitive milestone implemented**. Nested declaration and assignment
patterns, wildcards, parallel tuple literals, multiple returns, call RHSs, and
forwarding work for `int`, `float`, and `bool` leaves. Text and resource leaves
remain pending.
This is an implementation plan; public semantics belong in the language
reference when the feature is delivered.

Helio currently spells functions `func` and bindings `val`/`var`. The `fn` and
`let` spellings in the feature request are illustrative; this proposal does
not introduce keyword aliases.

## 1. Grammar / syntax rules

```text
ReturnType     := Type | ReturnShape
ReturnShape    := "(" ReturnType "," ReturnType ("," ReturnType)* ")"
Pattern        := Name | "_" | TuplePattern
TuplePattern   := "(" Pattern "," Pattern ("," Pattern)* ")"
TupleRhs       := "(" RhsPart "," RhsPart ("," RhsPart)* ")"
RhsPart        := ScalarExpr | TupleRhs
Declaration    := ("val" | "var") TuplePattern "=" (TupleRhs | MultiCall) ";"
Assignment     := TuplePattern "=" (TupleRhs | MultiCall) ";"
Return         := "return" (TupleRhs | MultiCall) ";"
```

`MultiCall` is a call whose declared result is a `ReturnShape`. A scalar
`Type` in a return shape uses the existing type grammar, including generic
types. The two or more elements at every tuple node are required: `(x)` stays
a grouped expression and `(x,)` is rejected. Trailing commas are excluded
in this first syntax slice. Parenthesized scalar subexpressions remain legal
at leaf positions. A tuple RHS is recognized only in a destructuring
declaration, destructuring assignment, or multi-return `return`; it is never
a general expression. A multi-return call can also be forwarded directly by
`return other();` when shapes agree. Multi-return functions require an
explicit `return`; a final tuple expression is not an implicit return.

```helio
func split() -> (int, (bool, string)) {
    return (4, (true, "ready"));
}

val (number, (ok, label)) = split();
var (left, right) = (1, 2);
(left, right) = (right, left);
val (_, (flag, _)) = split();
```

The `split()` snippet remains proposed because its `string` leaf is unsupported.
Call-based forms with primitive leaves are implemented.
Only identifiers and `_` may be leaves of an LHS pattern in this slice;
field and index targets need separate address and aliasing rules.

## 2. Semantic and type-checking rules

The checker represents a return shape as an ordered tree of leaf types.
Tuple syntax does not create a value type, symbol type, type argument, field
type, parameter type, array element type, or callable value. A multi-return
call is legal only as the whole RHS of a tuple declaration/assignment or as
the whole expression of a matching multi-return `return`. It cannot be used
in a scalar expression, as an argument, or as one element of a tuple literal.
In particular, `val x = split();` fails before C emission, even if `x` has a
type annotation. Likewise `val x = (1, 2);` has no tuple value to bind.

Shapes match recursively: tuple nodes have the same arity at each level and
leaf types match exactly under existing type rules. A flat `(int, bool,
string)` differs from `(int, (bool, string))` despite the same leaf order.
Declaration patterns infer each named leaf type; every name in one pattern
must be distinct. Reassignment requires each named target to be an existing,
mutable binding with the matching type. `_` binds nothing and accepts any
leaf type. Existing provenance, move, and escape checks apply to every leaf;
the checker must reject two reads or moves of the same consumed source.
`void` and a bare arena capability cannot be return leaves. A discarded
move-only leaf must still receive its normal cleanup in the temporary scope.

All RHS leaf expressions evaluate exactly once, left to right in depth-first
flattening order, before any target is written. This includes `_` positions.
For a multi-return call, evaluate the call and capture its whole C result
once, then expose its flattened fields to the same assignment phase. Check
RHS reads against the pre-assignment binding state; apply moves and target
writes only after validation succeeds. Nested tuple literals contain only
scalar expressions at their leaves. Every path in a multi-return function
must return the declared shape explicitly.

Representative compile-time errors:

| Source | Reason |
| --- | --- |
| `val x = split();` | Multi-return call needs a matching destructuring pattern. |
| `val x = (1, 2);` | Tuple literal has no standalone value type. |
| `val (a, b) = (1, (2, 3));` | Shape mismatch at the second element. |
| `val (a, a) = (1, 2);` | Duplicate binding in one pattern. |
| `(immutable, other) = pair();` | Reassignment of a `val` target. |
| `(a, b) = (1, true);` | Leaf type mismatch, if `b` is not `bool`. |
| `consume(split());` | Multi-return call used as a scalar argument. |

Diagnostics should point to the offending pattern component, RHS component,
or call, with the usual source span and caret. Reject shape and type errors
in the frontend before invoking `cc`.

## 3. AST representation changes

The primitive implementation uses a private `T_TUPLE` descriptor with ordered
child types and source spans. A function signature stores either an ordinary
result type or this return shape. The descriptor cannot be bound to a Helio
symbol. Only concrete primitive leaves are accepted today; generic and
resource leaves need further specialization and lifetime rules.

Add `PatternName`, `PatternWildcard`, and `PatternGroup` nodes for LHS syntax;
add `TupleRhsGroup` nodes for RHS/return syntax. Keep scalar expressions as
existing AST nodes at leaves. Checked destructuring statements retain a
flattened mapping from each RHS leaf (or returned C field) to its LHS leaf,
plus its type, span, provenance, and move/cleanup information. A direct
multi-return forwarding statement stores the call and matching shape. Parser
entry points distinguish `(` followed by a top-level comma from grouped
expressions using lookahead or a tentative parse that restores state; nested
groups use the same rule. Both `stage0/seed_parser.c` and
`compiler/parser.hlo` must produce equivalent AST and spans through the C
bridge.

## 4. C codegen / lowering examples

Intern one private C99 typedef per concrete, shape-sensitive return
signature. Flatten leaves depth first, give fields deterministic names, and
mangle the full tree and concrete leaf type identities into a collision-safe
symbol. Functions with an identical concrete shape share this typedef so a
direct `return other();` is C type-correct. The illustrative name below is
shortened. A
`typedef struct { ... } Name;` is a named alias to an anonymous C struct and
can be returned by value in C99. Emit its definition before function
prototypes and calls. Do not expose this C representation as a Helio type.

```c
typedef struct {
    int64_t f0;
    bool f1;
    HString f2;
} h_ret_i_b_s__nested;

static h_ret_i_b_s__nested h_f_split(void) {
    int64_t __tmp_0 = 4;
    bool __tmp_1 = true;
    HString __tmp_2 = h_string("ready", 5);
    h_ret_i_b_s__nested __ret = { __tmp_0, __tmp_1, __tmp_2 };
    return __ret;
}
```

Snapshot return leaves before struct initialization because C does not
guarantee source order for initializer expressions with side effects. Existing
return cleanup and caller-provided storage rules must be applied per leaf
before returning the struct. For a nested call result, unpack fields in the
same depth-first order:

```c
int64_t number;
bool ok;
HString label;
{
    h_ret_i_b_s__nested __tmp_3 = h_f_split();
    int64_t __tmp_4 = __tmp_3.f0;
    bool __tmp_5 = __tmp_3.f1;
    HString __tmp_6 = __tmp_3.f2;
    number = __tmp_4;
    ok = __tmp_5;
    label = __tmp_6;
}
```

The C declarations precede the temporary block so the new Helio bindings
remain visible afterward. The block contains evaluation/snapshot and
assignment phases. For swaps, capture *all* RHS values first:

```helio
(left, right) = (right, left);
```

```c
{
    int64_t __tmp_0 = right;
    int64_t __tmp_1 = left;
    left = __tmp_0;
    right = __tmp_1;
}
```

Nested patterns flatten in source order. Wildcard targets still force their
RHS evaluation, but skip final assignment:

```helio
(a, (b, _)) = (next_a(), (next_b(), side_effect()));
```

```c
{
    int64_t __tmp_0 = h_f_next_a();
    int64_t __tmp_1 = h_f_next_b();
    int64_t __tmp_2 = h_f_side_effect();
    a = __tmp_0;
    b = __tmp_1;
    (void)__tmp_2;
}
```

Use exact C leaf types, never compiler-specific `auto`. Generated temporary
names are compiler-reserved and unique per function. For resource leaves,
carry move and cleanup operations through the snapshots and discarded fields
so the C block preserves Helio's ownership rules.

## 5. Edge cases and constraints

- `(x)` is grouping, not a pattern; `(x,)`, empty tuples, and trailing commas
  are syntax errors in tuple positions.
- A scalar return function and a multi-return function with one leaf are
  distinct concepts; the latter cannot be spelled with this grammar.
- Tuple syntax is unavailable in parameters, struct fields, arrays, generic
  type arguments, standalone expressions, and call arguments. There is no
  indexing, comparison, storage, or assignment of a whole tuple value.
- A multi-return call used as a bare statement needs an explicit discard
  policy. This initial slice rejects it; use a wildcard pattern of matching
  shape when every result should be ignored.
- A wildcard evaluates and disposes of its RHS leaf under normal ownership
  rules. Duplicate LHS names, immutable targets, and aliasing moves are
  checked before emission.
- Multi-return signatures form part of function identity and generic
  specialization. Flattening does not erase structural shape. Named/default
  call arguments keep their existing evaluation order before the result is
  captured once.
- Generated C99 must compile with strict warnings, preserve deterministic
  emission, and match Stage 0/1/2 output. Implement and verify seed and hosted
  parser/checker bridges, codegen, negative diagnostics, nested/swap/wildcard
  runtime cases, reference docs, and editor syntax before checking the backlog
  item complete.
