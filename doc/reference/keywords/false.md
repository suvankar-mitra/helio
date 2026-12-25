# `false`

The lowercase boolean literal for falsity. Its type is `bool`, not `int`.

```helio
func main() {
    val ready: bool = false;
    println(!ready);
}
```

`!` negates the value, so this prints `true`.

[Complete example](../../examples/basics/primitive_values_and_scopes.hlo)
