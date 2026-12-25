# `var`

Declares a mutable local binding.

```text
var name [":" Type] "=" Expr ";"
```

The initializer and optional annotation follow the same rules as `val`. A
`var` may be reassigned only with the same type. Writable struct fields and
array elements must be rooted in a `var`. Rebinding an owned handle moves its
source.

```helio
func main() {
    var count = 1;
    count += 2;
    println(count);
}
```

See [bindings and mutability](../concepts/bindings-and-mutability.md).

`+=` adds two to the previous value, so this prints `3`.

[Complete example](../../examples/basics/primitive_values_and_scopes.hlo)
