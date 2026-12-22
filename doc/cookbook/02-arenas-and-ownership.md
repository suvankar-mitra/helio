# 02 · Arenas and ownership

## Move a buffer and keep a view

`alloc(arena_name, count, initial)` evaluates the initial value once and
copies it into each element. It returns an `owned[T]` handle. Use a `var`
handle to write elements. `slice(buffer, start, end)` creates a read-only
`view[T]` over a half-open interval and also accepts a view as input.

```helio
func read_first(items: view[int]) -> int {
    items[0];
}

func consume(items: owned[int]) -> int {
    items[1];
}

func main() {
    arena scratch {
        val original = alloc(scratch, 4, 7);
        val middle = slice(original, 1, 3);
        var buffer = original;
        buffer[1] = 9;
        println(read_first(middle));
        println(consume(items: buffer));
        println(middle.len);
    }
}
```

```text
9
9
2
```

Binding, assigning, or passing an owned handle moves it. The checker rejects
subsequent reads through the source, including `.len`. A moved binding
cannot be revived. At a control-flow join an owned handle must be live on
every path that reaches a read. The view aliases the buffer, sees the write,
and remains usable after the move because the arena owns the backing storage.
Both handles provide `.len` and checked indexing. Slices also check their
endpoints.

## Keep scratch allocations inside an iteration

```helio
func take(items: owned[int]) -> int {
    items[0];
}

func main() {
    var total = 0;
    for n in 0..4 {
        arena iteration {
            val sample = alloc(iteration, 1, n);
            if n == 1 { continue; }
            if n == 3 { break; }
            total += take(sample);
        }
    }
    println(total);
}
```

```text
2
```

A repeating loop body or condition cannot move a handle declared outside
that loop. A range loop evaluates its bounds once per entry, so the move
check uses the enclosing context for those expressions. Allocate in the loop
body when each iteration needs a handle to consume. To reuse a buffer across
iterations, keep its handle live and use indexing or pass a view.

The checker uses lexical scope depth and arena identity to reject storing an arena-backed value
in a binding that could outlive its arena. For example, assigning a view from
an inner arena to a variable declared in an outer arena fails with
`scoped value would escape its arena`. Owned handles and views can be
parameters, but cannot be returned or stored as array elements or struct
fields. A helper can return caller-owned storage when its signature says
`func make(memory: arena) -> owned[int] in memory`: the caller's `memory`
is exactly the arena that keeps the result alive.

An `owned[T]` or `view[T]` parameter remains a normal handle; only a scoped
return needs an `in memory` contract. Capabilities are non-owning: passing one
never transfers, resets, or destroys the arena. `relocate` and
transferable `owned[arena]` are intentionally not implemented; rejecting them
preserves the runtime's deterministic stack-order teardown invariant. An arena
name is otherwise only valid as the first argument to `alloc`.

The allocation and bounds checks lower to [the C99 runtime](../../runtime/helio_rt.h).
Generated C destroys the arenas that a scope exit leaves, including when
`return`, `break`, or `continue` crosses an arena boundary.
The [arena scope exits example](../examples/memory/arena_lifetimes_and_scope_exits.hlo)
exercises each exit path. The [sieve](../examples/algorithms/sieve_of_eratosthenes.hlo)
uses one arena for the mutable marking buffer and passes a read-only view
to the reporting function.
