# Functions and calls

Functions are top-level [`func`](../keywords/func.md) declarations. Calls use
positional arguments followed by optional named arguments. Defaults are
constant expressions checked where declared; explicit arguments run once in
source order and omitted defaults then run in parameter order. Native builtins
accept positional arguments only.

Default expressions cannot call functions, capture other parameters or local
bindings, or contain side effects. They may use primitive and aggregate
literals, operators, indexing, field access, interpolation, and conditionals
with expression-only branches. Usual bounds and arithmetic checks apply when
the default is evaluated at the call site.

Callers automatically provide [storage for ordinary text results](string-interpolation.md#returned-text).
They also supply storage for [fresh arrays and byte buffers](arenas-and-lifetimes.md#returning-fresh-owned-collections).
This requires no extra source argument. Explicit arena parameters and
associated return contracts retain their declared meaning.

See the [named/default argument example](../../examples/functions/named_and_default_arguments.hlo).

Functions can also return [multiple primitive results](tuple-assignment.md)
with a nested return shape. A caller destructures the whole call, and a
matching function can forward it with `return other();`.

## Generic functions

A function may declare up to eight type parameters after its name:
`func identity[T](value: T) -> T { value; }`. Callers may put `[int]` after
`identity` to select its type, or let the compiler infer it from values, including through fixed
arrays (`[T; 2]` and length-independent `[T]`), `option[T]`, `result[T, E]`,
and [generic value structs](../types/structs.md#generic-value-structs).
Repeated uses of the same parameter must match exactly. Explicit arguments
must agree with inferred arguments. Trailing type parameters may have concrete
defaults, such as `func choose[T = int](value: T) -> T`. A default applies only
when the argument cannot be inferred. A type parameter used only in a return
type needs an explicit argument or a default. Type parameters may also appear
in return types and local annotations through these value forms.

Each distinct concrete parameter tuple creates one checked function body and
one deterministic C99 specialization. Recursive calls can reuse a signature.
The compiler rejects more than 128 specializations of one function. Type
parameters accept copyable values, move-only arena owners and owner structs.
Scoped `owned[T]` and `view[T]` handles may be type arguments when the generic
parameter does not appear in the function result. Owned handles move through
the call; views remain scoped to their arena. Owner values also move, so their
original bindings cannot be reused. `void` and arena capabilities are excluded.
Generic functions cannot return a scoped type parameter or use a scoped type
as a generic parameter default. The checker checks operations in the body
for each concrete type, so an operation valid for one specialization can fail
for another at compile time. There is no declared constraint syntax yet.

See [generic identity and recursion](../../examples/functions/generic_identity.hlo)
and [nested generic types](../../examples/functions/generic_nested_types.hlo),
[explicit arguments and defaults](../../examples/functions/generic_explicit_defaults.hlo),
and [owner transfer](../../examples/functions/generic_owner.hlo).

## Example

The first call uses the default and prints `5`. The second overrides `step` by name and prints `7`.

```helio
func advance(n: int, step: int = 1) -> int {
    n + step;
}

func main() {
    println(advance(4));
    println(advance(4, step: 3));
}
```
