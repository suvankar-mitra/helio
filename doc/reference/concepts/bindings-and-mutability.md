# Bindings and mutability

Use [`val`](../keywords/val.md) for a name that does not change and
[`var`](../keywords/var.md) for a binding that can be reassigned. Prefer
`val`; use `var` only when mutation is intended. Parameters and range indices
are immutable. Type inference uses the initializer; annotations check it.
