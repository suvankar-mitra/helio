# `else`

Adds the false branch to the immediately preceding `if`.

```text
else Block
else if Expr Block [else ...]
```

An `else` must directly follow an `if` block. An `else if` tests only after
earlier conditions were false. A chain used as a value must cover the final
false case.

```helio
func main() {
    val n = 0;
    println(if n > 0 { "positive"; } else { "zero or negative"; });
}
```

See [`if`](if.md).

Zero fails the test, so the `else` block supplies `zero or negative`.

[Complete example](../../examples/control-flow/if_statements_and_expressions.hlo)
