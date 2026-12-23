# `arena`

Creates a lexical allocation arena.

```text
arena name Block
```

The name is immutable and may be passed to allocation builtins. All its
backing allocations are reclaimed when its block exits normally or through
`return`, `break`, or `continue`. The checker rejects a scoped value that
would outlive its arena.

```helio
func main() { arena scratch { val values = alloc(scratch, 1, 7); println(values[0]); } }
```

See [arenas and lifetimes](../concepts/arenas-and-lifetimes.md).
