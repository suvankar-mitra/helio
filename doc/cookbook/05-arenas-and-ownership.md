# 05 · Arenas, ownership, and views

Fixed arrays have a source-known size. Use a lexical `arena` when a count is known only at runtime. The arena owns its allocations and frees them together when its block ends; Helio has neither a garbage collector nor manual `free`.

## Allocate a runtime-sized buffer

`alloc(arena_name, count, initial)` returns an `owned[T]` handle. Its initializer runs once, then is copied into each element. A `var` handle permits checked writes. Both owned handles and views have `.len` and checked reads. `slice(buffer, start, end)` creates a read-only `view[T]` over `[start, end)` without copying elements.

Start with [allocation and moves](../examples/memory/arena_allocation_and_owned_moves.hlo) and [views and subslices](../examples/memory/read_only_views_and_subslices.hlo).

## Build text incrementally

Use `buffer_new(memory)` for an empty `owned[buffer]`, or
`buffer_with_capacity(memory, expected_bytes)` when an approximate size is
known. The buffer API borrows its handle: `buffer_push`, `buffer_append`,
`buffer_clear`, `buffer_pop`, `buffer_len`, `buffer_capacity`, and `buffer_string` leave the
binding usable. The handle itself remains move-only when assigned, returned,
or passed to an ordinary `owned[buffer]` parameter.

Growth allocates replacement bytes in the same arena and copies the old
contents. Earlier backing allocations remain until arena exit, which keeps
growth safe without a garbage collector. Use `buffer_clear` to reuse current
capacity. `buffer_push` takes an `int` in `0..255`; invalid literals are
rejected by the checker and invalid dynamic values terminate with a runtime
error. `buffer_pop` removes and returns the last byte, and reports a runtime
error for an empty buffer.

`buffer_string` makes an immutable runtime-owned copy, not a borrowed view.
It is valid after later buffer mutations and after the arena ends. See the
[reusable buffers example](../examples/memory/reusable_buffers.hlo).

## Follow ownership and lifetime rules

Binding, assigning, or passing an owned handle transfers it. The source cannot then be read, including for `.len`. A view is copyable and can outlive a handle move because its arena owns the storage. A value backed by an inner arena cannot escape to an outer scope.

Functions may receive `owned[T]` or `view[T]`. Returning caller-owned storage requires a provenance contract such as `func make(memory: arena) -> owned[int] in memory`. Read [associated returns](../examples/memory/arena-associated-returns.hlo), [associated parameters](../examples/memory/arena-associated-parameters.hlo), and [arena scope exits](../examples/memory/arena_lifetimes_and_scope_exits.hlo). Leaving through `return`, `break`, or `continue` tears down every arena crossed.
