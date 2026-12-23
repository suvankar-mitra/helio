# `return`

Leaves the current function.

```text
return [Expr] ";"
```

`return;` is valid in a `void` function. A returned expression must match the
declared result type and is evaluated before crossed arenas are torn down.
Arena-backed handles and views cannot escape unless a declared arena-provenance
contract permits it.

```helio
func pick(ok: bool) -> int { if ok { return 1; } return 2; }
func main() { println(pick(false)); }
```
