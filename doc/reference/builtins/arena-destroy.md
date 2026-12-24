# `arena_destroy`

`arena_destroy(owner: arena_owner) -> void` consumes one positional owner
and releases its allocations immediately, including any relocated chunks.
Other arenas remain active regardless of creation order. Passing a borrowed
capability, a currently borrowed owner, or an already moved owner is a
compile-time error. [Automatic cleanup](../types/arena-owner.md) handles
owners left live at scope exit.

See the [transfer example](../../examples/memory/arena-owner.hlo).
