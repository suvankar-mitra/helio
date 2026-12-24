# `arena_new`

`arena_new() -> arena_owner` creates a fresh, empty arena. It takes no
arguments. Bind the result or pass it to a function that takes ownership.
Use [a scoped borrow](../types/arena-owner.md#access-and-lifetime) to allocate
in it. Allocation failure terminates the program.

See the [transfer example](../../examples/memory/arena-owner.hlo).
