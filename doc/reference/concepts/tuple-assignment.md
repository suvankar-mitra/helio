# Tuple assignment and multiple returns (primitive slice)

Tuple patterns let one statement declare or update several bindings. Functions
can return the same nested shape. This is syntax for parallel assignment and
multiple returns, not a tuple value type. Every leaf must be `int`, `float`,
or `bool`.

```text
ReturnShape = "(" ReturnPart "," ReturnPart {"," ReturnPart} ")"
ReturnPart  = int | float | bool | ReturnShape
Pattern     = "(" (name | "_" | Pattern) "," (name | "_" | Pattern)
              {"," (name | "_" | Pattern)} ")"
```

There is no one-element tuple or trailing comma form. Parentheses around one
scalar expression keep their ordinary grouping meaning.

```helio
val (count, ready) = (3, true);
var (left, (right, _)) = (1, (2, 99));
(left, (right, _)) = (right, (left, 0));

func inspect(n: int) -> (int, (bool, float)) {
    return (n + 1, (n > 0, 1.5));
}
val (count, (ready, weight)) = inspect(4);
```

Each tuple node needs at least two elements. Patterns can nest and contain
names or `_`. A wildcard creates no binding and does not write a target, but
its RHS expression still runs. A declaration uses `val` or `var` for every
named leaf; the compiler infers each leaf's type. Assignment requires existing
mutable bindings. Duplicate names in a declaration, an undefined target, a
type mismatch, and a mismatched nested shape are compile-time errors with
source spans. A tuple leaf cannot be `void`, text, a composite, or a scoped
resource in this slice.

RHS leaves evaluate exactly once, left to right through nested groups. A
tuple-returning call runs once, then its result is unpacked before any target
is written. The compiler captures all leaves before writing any target, so swaps work. An
RHS leaf may be a parenthesized scalar expression. Tuple literals are only
available as the whole RHS of a tuple declaration or assignment. They cannot
initialize one binding, be passed as arguments, or be stored as values.

A function spells a multiple return as `-> (Type, Type, ...)`, with nested
parentheses for nested shapes. Every tuple node needs at least two members.
The function must use an explicit `return (expr, expr, ...);` or forward a
matching tuple-returning call with `return other();`. Every path must return.
Shapes and leaf types must match exactly, including nesting. A call returning
several values can be used only as the whole RHS of a destructuring statement
or as the whole expression of a matching return. It cannot initialize one
binding, be passed as a scalar argument, appear inside a tuple literal, or be
discarded as a bare statement. A wildcard in a pattern can discard one leaf.
The current return shape accepts no text, resources, `void`, or generic leaves.

Run the [nested assignment example](../../examples/basics/tuple_assignment.hlo)
for evaluation order, wildcards, and a swap. Run the
[multiple return example](../../examples/functions/multiple_returns.hlo) for
forwarding and call-based destructuring. See the
[assignment lesson](../../cookbook/01-basics-and-ergonomics.md#update-several-variables-at-once)
and [function lesson](../../cookbook/03-functions-and-data.md#return-several-values).
