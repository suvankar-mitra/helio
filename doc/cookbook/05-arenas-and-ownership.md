# 05 · Arenas, ownership, and views

Fixed arrays have a source-known size. Use a lexical `arena` when a count is known only at runtime. The arena owns its allocations and frees them together when its block ends; Helio has neither a garbage collector nor manual `free`.

## Choose between an array, an owned handle, and a view

These types solve different problems. In particular, a view is not an array
with its length omitted from the type declaration.

| Type | Length | What happens when passed to a function? |
| --- | --- | --- |
| `[int; 3]` | Fixed at compile time | Copies all three values. |
| `owned[int]` | Chosen at allocation time | Moves the handle; the original binding cannot be used afterward. |
| `view[int]` | Chosen when sliced | Copies only the read-only access handle; both views refer to the same storage. |
| `arena` | Not a collection | Delegates access to allocate in the caller's arena. |

Use a fixed array for small, known-size value data. Use `owned[T]` for
arena-backed storage and `view[T]` when a function should read a portion of
that storage without taking ownership or copying the elements.

## Allocate a runtime-sized buffer

`alloc(arena_name, count, initial)` returns an `owned[T]` handle. Its initializer runs once, then is copied into each element. A `var` handle permits checked writes. Both owned handles and views have `.len` and checked reads. `slice(buffer, start, end)` creates a read-only `view[T]` over `[start, end)` without copying elements.

Start with [allocation and moves](../examples/memory/arena_allocation_and_owned_moves.hlo) and [views and subslices](../examples/memory/read_only_views_and_subslices.hlo).

## Read dynamic storage through a function

The following function can sum any number of integers in a view. The
caller passes a view over part of an allocated buffer, not a fixed array.

```helio
func sum(values: view[int]) -> int {
    var total = 0;
    for i in 0..values.len {
        total += values[i];
    }
    total;
}

func main() {
    arena scratch {
        var numbers: owned[int] = alloc(scratch, 4, 0);
        numbers[0] = 10;
        numbers[1] = 20;
        numbers[2] = 30;
        val first_two: view[int] = slice(numbers, 0, 2);
        println(sum(first_two));
        println(numbers.len);
    }
}
```

```text
30
4
```

The buffer remains usable after the call because it was sliced, not moved.
The view cannot be used after the arena ends, and writes must go through a
mutable owner. See [scoped handles](../reference/types/scoped-handles.md),
[`alloc`](../reference/builtins/alloc.md), and
[`slice`](../reference/builtins/slice.md) for the exact rules.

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

When a scratch result should survive, promote the scratch arena before leaving
it: `relocate(scratch, retained);` transfers its allocations to the immediately
enclosing owner without copying. The scratch name is then consumed; see
[the relocation example](../examples/memory/arena-relocation.hlo) and the
[canonical contract](../reference/builtins/relocate.md).
