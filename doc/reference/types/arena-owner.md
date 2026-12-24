# `arena_owner`

An `arena_owner` owns one arena and the responsibility to release its storage.
Create it with [arena_new](../builtins/arena-new.md). Bindings, assignments,
function arguments and returns transfer ownership without copying the
allocations. A function can return an owner without an `in` annotation.

```helio
func make() -> arena_owner { arena_new(); }
func main() {
    val pool = make();
    arena memory in pool {
        val items = alloc(memory, 1, 42);
        println(items[0]);
    }
    arena_destroy(pool);
}
```

## Access and lifetime

`arena memory in pool { ... }` exclusively borrows a named owner. Inside the
block, `memory` is an [arena capability](../keywords/arena.md). Pass it to
allocation functions or use it as the destination of nested relocation.
The checker reserves `pool` during the borrow except when a direct struct
return consumes it together with its data. It rejects relocating the borrowed
capability as a source, and letting scoped handles escape the borrow.
Ending the borrow keeps the allocations alive. A later block can borrow
the same owner again.

Each live local or parameter releases its arena on scope exit, including
early returns, propagation and loop transfers. Replacing a live `var`
releases the previous arena after evaluating the replacement. Discarding
a newly returned owner releases it immediately. [arena_destroy](../builtins/arena-destroy.md)
allows earlier release in any order. A moved binding is unusable, even as an
assignment target. A move on a path that can reach a later read prevents
that read. Repeating loops cannot consume an owner from an outer scope.

## Storage rules

An owner can be stored in a [move-only struct](structs.md#move-only-owner-structs)
with handles belonging to that owner. Fixed arrays, growable
arrays, `owned[T]` and `view[T]` elements, and tagged payloads reject owners.
A borrowed `arena` cannot be stored in these containers either.
[Tagged values](tagged-types.md) can carry scoped owned handles or views
subject to their existing move and escape rules. Copyable aggregates and
dynamic array elements cannot contain those handles, even through a tag.

See the [transfer example](../../examples/memory/arena-owner.hlo).
