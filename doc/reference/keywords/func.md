# `func`

Declares a top-level function.

```text
func name("(" [Param {"," Param} [","]] ")") ["->" Type ["in" arena]] Block
Param = name ":" Type ["=" constant Expr]
```

Parameters are immutable and typed. The default result is `void`; a non-void
function must return a matching expression on every path that reaches its end.
The final expression of its block is an implicit return. Calls may be
recursive or refer to later declarations. `main` takes no parameters and
returns `void` or `int`.

```helio
func add(a: int, b: int = 1) -> int { a + b; }
func main() { println(add(4, b: 2)); }
```

See [functions and calls](../concepts/functions-and-calls.md).

Parameters of type `arena` permit allocation into caller-owned storage.
An arena-backed return type requires the `in arena_parameter` clause; a return
without it is rejected. See [arenas and lifetimes](../concepts/arenas-and-lifetimes.md).
