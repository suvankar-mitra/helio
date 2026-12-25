# `tag`

Introduces an `option` or `result` variant value.

```text
tag option[T].some(Expr)
tag option[T].none()
tag result[T, E].ok(Expr)
tag result[T, E].err(Expr)
```

The payload must match the selected tagged type. `tag` is contextual: it is
otherwise an ordinary identifier. See [recoverable errors](../concepts/recoverable-errors.md).

## Example

The constructor wraps an integer. Only the `some` branch can read it. This prints `7`. Replace the initializer with `tag option[int].none()` to print `missing`.

```helio
func main() {
    val item = tag option[int].some(7);
    match item {
        some(n) { println(n); }
        none { println("missing"); }
    }
}
```

[Complete example](../../examples/recoverable-errors/option_value_or_absence.hlo)
