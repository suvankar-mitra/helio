# Bindings and mutability

Use [`val`](../keywords/val.md) for a name that does not change and
[`var`](../keywords/var.md) for a binding that can be reassigned. Prefer
`val`; use `var` only when mutation is intended. Parameters and range indices
are immutable. Type inference uses the initializer; annotations check it.

## Example

`step` stays fixed while `total` changes. The loop adds two three times and prints `6`.

```helio
func main() {
    val step = 2;
    var total: int = 0;
    for i in 0..3 { total += step; }
    println(total);
}
```

[Complete example](../../examples/basics/primitive_values_and_scopes.hlo)
