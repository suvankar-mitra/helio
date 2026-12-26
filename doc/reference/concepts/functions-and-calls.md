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

## Generic functions

A function may declare up to eight type parameters after its name:
`func identity[T](value: T) -> T { value; }`. Each type parameter must occur
in at least one required parameter type. The caller supplies ordinary values;
the compiler infers each type from those arguments, including through fixed
arrays (`[T; 2]` and length-independent `[T]`), `option[T]`, `result[T, E]`,
and [generic value structs](../types/structs.md#generic-value-structs).
Repeated uses of the same parameter must match exactly. Function type
arguments are not written at the call site. Type parameters may also appear
in return types and local annotations through these value forms.

Each distinct concrete parameter tuple creates one checked function body and
one deterministic C99 specialization. Recursive calls can reuse a signature.
The compiler rejects more than 128 specializations of one function. Type
parameters currently accept copyable value types, including primitives,
fixed arrays and copyable structs. `void`, arena capabilities, owned handles,
views, owners and structs containing resources are excluded. Generic
parameter defaults and generic scoped handles are not yet supported. The
checker checks operations in the body
for each concrete type, so an operation valid for one specialization can fail
for another at compile time. There is no declared constraint syntax yet.

See [generic identity and recursion](../../examples/functions/generic_identity.hlo)
and [nested generic types](../../examples/functions/generic_nested_types.hlo).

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
