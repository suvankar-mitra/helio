# `option[T]`

Represents a present value (`some`) or absence (`none`). Construct it with
`tag option[T].some(value)` or `tag option[T].none`, and inspect it
exhaustively with [`match`](match.md). See [recoverable errors](../concepts/recoverable-errors.md).
