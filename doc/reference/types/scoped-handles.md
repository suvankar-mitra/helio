# Scoped handles

| Type | Construct using | Access and transfer |
| --- | --- | --- |
| `owned[T]` | [`alloc`](../builtins/alloc.md) | Grow with [array_push](../builtins/array-push.md) and shrink with [array_pop](../builtins/array-pop.md). Checked indexing and `.len`; writes through a `var` root; move-only. |
| `view[T]` | [`slice`](../builtins/slice.md) | Checked read-only indexing and `.len`; copyable alias. |
| `owned[buffer]` | [`buffer_new`](../builtins/buffer-new.md), [`buffer_with_capacity`](../builtins/buffer-with-capacity.md) | Move-only growable byte buffer accessed through buffer builtins. |
| `arena` | Active lexical arena or forwarded capability parameter | Allocation access, without taking ownership of the arena. |

The element type `T` must be a non-scoped value type other than `void`.
The storage length is determined at runtime, unlike a fixed-size array.
The checker prevents a value from escaping its arena and rejects reads after
a move. Copying a view does not copy the backing elements. See
[ownership and moves](../concepts/ownership-and-moves.md) and
[views](../concepts/views.md).

The `arena` parameter type provides access to a caller's arena without
transferring its lifetime. A function can return scoped storage through
an explicit `in arena_parameter` contract. See
[arenas and lifetimes](../concepts/arenas-and-lifetimes.md) for details.

[Owner structs](structs.md#move-only-owner-structs) can transfer an associated
array, view or buffer together with its arena.

## Automatic local storage

`alloc(count, initial)`, `buffer_new()` and `buffer_with_capacity(capacity)`
use a private arena shared with temporary text at the same lifetime.
An explicit arena block does not change this choice. Automatic arrays can
contain strings, including those nested in copyable values. Overwriting or
popping an element can leave its bytes allocated until the arena exits.

An allocation used only in one loop iteration is reclaimed when that
iteration ends, including a false condition, a jump or an early return.
Range bounds run once in the enclosing scope. Saving an owner or slice
in an outer binding keeps the allocation in the enclosing iteration or
function that covers that binding. All possible sources count at a branch
or across repeated assignments. Replacements can accumulate until that
scope exits. A buffer snapshot has a separate string lifetime. See
[iteration collections](../../examples/memory/iteration-collections.hlo).

Moving the handle or taking a slice preserves its storage lifetime.
A function can return a [fresh owned result](../concepts/arenas-and-lifetimes.md#returning-fresh-owned-collections)
in caller storage. Automatic views cannot be returned. The private arena
cannot be named, borrowed or relocated. It cannot satisfy an explicit
arena association for a parameter, return or owner field.
See [local collections](../../examples/memory/local-collections.hlo).

## Examples

- [Arena allocation and owned moves](../../examples/memory/arena_allocation_and_owned_moves.hlo)
- [Read-only views and subslices](../../examples/memory/read_only_views_and_subslices.hlo)
- [Reusable buffers](../../examples/memory/reusable_buffers.hlo)

## Example

Assignment transfers the handle to `current`. This prints `5`. Trying to read `original[0]` after the transfer is a compile-time error.

```helio
func main() {
    val original: owned[int] = alloc(2, 5);
    val current = original;
    println(current[0]);
}
```
