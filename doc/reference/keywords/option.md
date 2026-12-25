# `option[T]`

Represents a present value (`some`) or absence (`none`). Construct it with
`tag option[T].some(value)` or `tag option[T].none()`, and inspect it
exhaustively with [`match`](match.md). See [recoverable errors](../concepts/recoverable-errors.md).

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
