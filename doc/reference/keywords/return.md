# `return`

Leaves the current function.

```text
return [Expr] ";"
```

`return;` is valid in a `void` function. A returned expression must match the
declared result type and is evaluated before crossed arenas are torn down.
An owned return requires a [fresh result](../concepts/arenas-and-lifetimes.md#returning-fresh-owned-collections)
or an explicit `in` contract. A returned view needs an explicit contract.

```helio
func pick(ok: bool) -> int { if ok { return 1; } return 2; }
func main() { println(pick(false)); }
```
