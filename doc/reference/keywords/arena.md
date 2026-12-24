# `arena`

Creates a lexical allocation arena, or declares an arena capability parameter.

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

In a function signature, `memory: arena` declares a capability supplied by
the caller. The called function does not destroy that arena. See the
[associated-return example](../../examples/memory/arena-associated-returns.hlo).

An inner lexical owner may be consumed with `relocate(inner, outer);` to
promote its allocations into its immediately enclosing arena. See
[arenas and lifetimes](../concepts/arenas-and-lifetimes.md#relocating-an-arena-owner).
