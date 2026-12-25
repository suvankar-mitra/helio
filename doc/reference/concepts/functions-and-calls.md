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
