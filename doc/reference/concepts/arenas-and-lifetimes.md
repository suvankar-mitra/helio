# Arenas and lifetimes

An [`arena`](../keywords/arena.md) owns dynamic allocations for one lexical
block. It frees them in bulk on fallthrough or when a `return`, `break`, or
`continue` leaves the block. There is no garbage collector or manual
per-allocation free.

A separate [arena_owner](../types/arena-owner.md) can move between functions.
Use `arena name in owner { ... }` to borrow it for a block.

For local arrays and byte buffers, [omit the arena](../types/scoped-handles.md#automatic-local-storage)
for iteration or function storage. An explicit argument selects that exact arena.

## Passing an arena to a function

A function can declare an immutable capability parameter of type `arena`.
A caller supplies an active lexical arena or forwards an arena parameter.
The function can allocate in that arena, but does not own or destroy it.
A capability is not a first-class value that can be stored in an ordinary
binding or returned.

## Returning fresh owned collections

A function with result `owned[T]` or `owned[buffer]` and no `in` clause
promises a fresh allocation. Each reachable explicit return, implicit
tail and `? else return` fallback must produce an automatic constructor,
a move from one, or a call with the same guarantee. All possible origins
at a branch or reassigned binding must qualify. Recursive forwarding
requires a path to a concrete allocation without depending on the same
unproven calls. A cycle that only forwards is rejected.

The caller provides a live destination, including for empty collections.
It can grow the result after the callee exits. Forwarding functions pass
the destination through. A temporary result in a loop can be reclaimed
after that iteration. A saved slice can keep the backing allocation alive
longer. See [fresh collections](../../examples/memory/fresh-collections.hlo).

An incoming owner, a view and an allocation made with an explicit arena
cannot satisfy this promise. Arrays containing strings require an explicit
arena. Scoped tagged results and views still require a declared lifetime.
A byte buffer may contain text.

## Returning arena-backed storage

Use `in name` to associate the returned handle with a specific arena
parameter. Every return must belong to that arena.

```helio
func fill(destination: arena) -> owned[int] in destination {
    alloc(destination, 3, 14);
}

func main() {
    arena memory {
        val values = fill(memory);
        println(values[2]);
    }
}
```

The checker verifies that the returned value belongs to the named arena,
and tracks that identity at the call site. This also works when a function
forwards a caller-provided arena to another function. If several arenas
are passed, the return contract still identifies just one of them.
Passing the same arena as more than one parameter is allowed.

A callee cannot return storage allocated in its own local arena. Ordinary
`view[T]` and `owned[T]` parameters can be consumed or read within a call,
but their provenance is not established by merely passing them alongside
an arena capability.

## Escape checks and limitations

The checker rejects a scoped value stored in a binding that might outlive
its arena. For reassignment, the relevant scope is the binding's declaration
scope. Scoped handles cannot be direct array elements or ordinary struct fields.
[Owner structs](../types/structs.md#move-only-owner-structs) can carry
associated handles with their arena.
Moving an owned handle does not move or destroy its backing arena.

## Temporary text

String concatenation (`+`) and interpolation evaluated inside an arena create
an immutable `string` whose bytes belong to that arena. This is useful for
long-running programs that build short-lived messages: the allocations are
released together when the block exits. The normal `string` APIs accept the
temporary value while the arena is active.

```helio
func main() {
    arena message {
        val label = "item" + " #" + "7";
        println("built: $label");
    }
}
```

Temporary text cannot escape into an outer binding or ordinary return. A
function can return it with the same `in arena_parameter` association used by
other scoped values. In the absence of a visible arena, Helio uses
[automatic text storage](string-interpolation.md#automatic-text-storage) for
local messages in functions and loop iterations. Private storage cannot be named, borrowed,
passed or targeted by relocation. The compiler can also supply a hidden
destination for [ordinary returned text](string-interpolation.md#returned-text).
This does not permit returning temporary text from a local explicit arena.

## Relocating an arena owner

`relocate(source, destination);` consumes an active inner arena owner and
promotes all of its allocations to its immediately enclosing arena. No data is
copied: existing `owned[T]` handles and `view[T]` values remain valid, now for
the destination arena's lifetime. The source name is moved and cannot be used
again. Its normal lexical teardown is transferred to the destination.

```helio
arena retained {
    arena scratch {
        val items = alloc(scratch, 2, 7);
        relocate(scratch, retained);
        println(items[1]);
    }
}
```

Relocation is deliberately constrained to an active arena and its immediately
enclosing owner. This preserves deterministic LIFO cleanup while giving a
completed scratch arena a safe, zero-copy promotion path. Passing an `arena`
parameter remains a borrow: it delegates allocation access, never teardown
responsibility.

## Examples

- [Combining lexical scratch space with a transferable report](../../examples/memory/lexical-and-owned-arenas.hlo)
- [Allocating into a caller's arena](../../examples/memory/arena-associated-returns.hlo)
- [Allocating through another function](../../examples/memory/transitive-arena-allocation.hlo)
- [Multiple arena capabilities](../../examples/memory/multiple-arena-capabilities.hlo)
- [Scope exits](../../examples/memory/arena_lifetimes_and_scope_exits.hlo)
- [Arena relocation](../../examples/memory/arena-relocation.hlo)
