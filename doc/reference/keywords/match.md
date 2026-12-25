# `match`

Exhaustively handles an `option[T]` or `result[T, E]`.

```text
match Expr "{" some(name) Block none Block "}"
match Expr "{" ok(name) Block err(name) Block "}"
```

Helio evaluates the expression after `match` once. Each required arm must appear exactly once;
order does not matter. A value-producing match requires matching result types
on arms that reach its join. Matching a value containing an owned handle
consumes that value.

```helio
func main() {
    val value = tag option[int].some(42);
    match value {
        some(n) { println(n); }
        none { println("missing"); }
    }
}
```

See [recoverable errors](../concepts/recoverable-errors.md).

This prints `42`. Only `some` binds `n`. For a common source of optional values, see [parse_int](../builtins/parse-int.md).

[Complete example](../../examples/basics/text_inspection_and_parsing.hlo)
