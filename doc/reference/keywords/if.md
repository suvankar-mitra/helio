# `if`

Selects a branch using a `bool` condition. It can be a statement or an
expression.

```text
if Expr Block [else (Block | if Expr Block ...)]
```

An `if` expression requires `else`; every branch reaching the join must
produce the same type. Branches have their own lexical scopes. A standalone
`if` ends at `}`; an `if` used as a value ends with `;`.

```helio
func main() { val n = 3; println(if n > 0 { "positive"; } else { "not positive"; }); }
```

See [conditionals](../concepts/conditionals.md).
