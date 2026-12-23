# `in`

Separates a range-loop index from its bounds, or associates a scoped function
result with an arena parameter.

```text
for name in start ".." end Block
func name(..., memory: arena) -> owned[T] in memory Block
```

The range form does not test membership and Helio has no collection-iteration
form. See [`for`](for.md). The return-type form names an arena parameter
of the same function; the checker verifies that the returned scoped value
belongs to that arena. See [arenas and lifetimes](../concepts/arenas-and-lifetimes.md)
and the [associated-return example](../../examples/memory/arena-associated-returns.hlo).
