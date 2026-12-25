# `val`

Declares an immutable local binding.

```text
val name [":" Type] "=" Expr ";"
```

An initializer is required. Its type is inferred unless an annotation is
given, in which case it must match exactly. A `val` cannot be reassigned, nor
can its fields or array elements be mutated. A nested scope may shadow it.
Initializing from an `owned[T]` handle moves that handle.

```helio
func main() {
    val answer: int = 42;
    println(answer);
}
```

See [bindings and mutability](../concepts/bindings-and-mutability.md).

This prints `42`. Reassigning `answer` would be a compile-time error.

[Complete example](../../examples/basics/primitive_values_and_scopes.hlo)
