# `result[T, E]`

Represents a success (`ok`) or failure (`err`) carrying a value. Construct it
with `tag result[T, E].ok(value)` or `.err(reason)` and inspect it
exhaustively with [`match`](match.md). See [recoverable errors](../concepts/recoverable-errors.md).
