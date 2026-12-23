# `tag`

Introduces an `option` or `result` variant value.

```text
tag option[T].some(Expr)
tag option[T].none
tag result[T, E].ok(Expr)
tag result[T, E].err(Expr)
```

The payload must match the selected tagged type. `tag` is contextual: it is
otherwise an ordinary identifier. See [recoverable errors](../concepts/recoverable-errors.md).
