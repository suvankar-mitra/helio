# `func`

Declares a top-level function.

```text
func name ["[" TypeParam {"," TypeParam} "]"] "(" [Param {"," Param} [","]] ")" ["->" (Type | ReturnShape) ["in" arena]] Block
Param = name ":" Type ["=" constant Expr]
ReturnShape = "(" ReturnPart "," ReturnPart {"," ReturnPart} ")"
```

Parameters are immutable and typed. The default result is `void`; a non-void
function must return a matching expression on every path that reaches its end.
The final expression of its block is an implicit return for a scalar result.
A [multiple return shape](../concepts/tuple-assignment.md) requires an explicit
return. Calls may be
recursive or refer to later declarations. `main` takes no parameters and
returns `void` or `int`.

```helio
func add(a: int, b: int = 1) -> int { a + b; }
func main() {
    println(add(4, b: 2));
}
```

See [functions and calls](../concepts/functions-and-calls.md).
Inferred type parameters on functions follow the
[generic function rules](../concepts/functions-and-calls.md#generic-functions).

Parameters of type `arena` permit allocation into caller-owned storage.
An `owned[T]` or `owned[buffer]` result without `in` must be
[fresh](../concepts/arenas-and-lifetimes.md#returning-fresh-owned-collections).
Other scoped results require an explicit `in arena_parameter` clause.

The named argument overrides the default, so this prints `6`. Omitting it would print `5`.

[Complete example](../../examples/functions/named_and_default_arguments.hlo)
