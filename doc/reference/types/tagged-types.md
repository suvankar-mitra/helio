# Options and results

`option[T]` represents `some(T)` or `none`; `result[T, E]` represents
`ok(T)` or `err(E)`. Construct them with [`tag`](../keywords/tag.md), inspect
them with exhaustive [`match`](../keywords/match.md), and use postfix `?` to
propagate a compatible failure. They can contain value or scoped types subject
to ordinary lifetime checking.
