# `relocate`

`relocate(source: arena, destination: arena)`

Consumes an active inner lexical arena and transfers its allocations to its
immediately enclosing arena. It returns `void`. Existing owned handles and
views keep their addresses and are subsequently associated with the destination
arena; growable buffers also allocate future replacement backing storage there.

Both arguments must be positional lexical arena names. `source` becomes moved
and cannot be used after the call. The destination must be the source's direct
enclosing arena. A block borrowing an [arena owner](../types/arena-owner.md)
can receive a relocation but cannot be its source.

```helio
func main() {
    arena retained {
        arena scratch {
            val values = alloc(scratch, 2, 7);
            relocate(scratch, retained);
            println(values[1]);
        }
    }
}
```

This prints `7` because the transferred allocation stays live in `retained`.

See [arenas and lifetimes](../concepts/arenas-and-lifetimes.md#relocating-an-arena-owner)
and the [runnable relocation example](../../examples/memory/arena-relocation.hlo).
