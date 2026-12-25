# `if`

Selects a branch using a `bool` condition. It can be a statement or an
expression.

```text
if Expr Block [else (Block | if Expr Block ...)]
```

An `if` expression requires a final `else`; every branch reaching the join
must produce the same type. Branches have their own lexical scopes. A
standalone `if` ends at `}`. A final expression within a branch ends with
`;`; when the conditional itself is used as a value, its enclosing statement
or expression determines the terminator. For example, inside a call the `if`
expression is followed directly by the argument separator or closing `)`.

```helio
func main() {
    val n = 3;
    println(if n > 0 { "positive"; } else { "not positive"; });
}
```

See [conditionals](../concepts/conditionals.md).

Because `3 > 0`, the first block supplies `positive` to `println`.

[Complete example](../../examples/control-flow/if_statements_and_expressions.hlo)
