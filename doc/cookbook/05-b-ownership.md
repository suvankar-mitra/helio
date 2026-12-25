# 05B · Ownership and views

When you pass a collection to a function, decide whether the function needs to read the elements or take responsibility for the handle. Start with read-only access.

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

### A view is a window, not a copy

Imagine `numbers` holding four elements. A slice from index `1` up to (but
not including) index `3` selects two elements, at positions 1 and 2. The
slice's own first index is `0`. If the original owner updates an element,
the view sees that change because they share the same backing allocation.

```helio
func main() {
    arena memory {
        var numbers = alloc(memory, 4, 0);
        numbers[1] = 10;
        numbers[2] = 20;
        val middle = slice(numbers, 1, 3);
        val second = slice(middle, 1, 2);
        println(middle.len);
        println(middle[0]);
        numbers[2] = 99;
        println(second[0]);
    }
}
```

```text
2
10
99
```

A view is read-only even if its binding is mutable. A copied view is another
read-only handle to the same underlying memory, not a copy of the data.
Invalid slice bounds trap; an empty slice is valid but cannot be indexed.

## Follow ownership and lifetime rules

Binding, assigning, or passing an owned handle transfers it. The source cannot then be read, including for `.len`. A view is copyable and can outlive a handle move because its arena owns the storage. A value backed by an inner arena cannot escape to an outer scope.

### Moving a handle does not move the storage

This is the central difference between owning a dynamic allocation and copying
an ordinary array or struct. The arena owns the memory, while exactly one
usable `owned[T]` handle gives owning access to that allocation. Assigning the
handle to another binding moves that access. It does not copy the elements,
free the allocation, or move its arena. A view made beforehand can remain
valid for the arena's lifetime.

```helio
func take(values: owned[int]) -> int {
    values[0];
}

func main() {
    arena memory {
        var original = alloc(memory, 2, 10);
        val window = slice(original, 0, 1);
        val renamed = original;
        println(renamed[0]);
        println(take(renamed));
        println(window[0]);
    }
}
```

```text
10
10
10
```

After `val renamed = original;`, `original` is moved. After `take(renamed)`,
`renamed` is moved. If you try printing either moved handle's `.len`, the
compiler rejects it. The view still works because `memory` is active; the
function `take` consumed a handle, not the arena. Use a `view[T]` parameter
instead when a function only needs to read a buffer and the caller should
retain its owning handle.

### Combine ownership with recoverable errors

You learned `option[T]` and `result[T, E]` in Chapter 04. These types can carry
arena-backed handles as payloads, for example `option[owned[int]]`. The outside
tagged value must follow the ownership and lifetime rules of the handle it
contains. Wrapping an owned handle in a tag moves it, and extracting the owned
payload consumes the move-only tagged value.

```helio
func first(optional: option[owned[int]]) -> int {
    match optional {
        some(values) { values[0]; }
        none { 0; }
    };
}

func main() {
    arena memory {
        val data = alloc(memory, 1, 42);
        val wrapped = tag option[owned[int]].some(data);
        println(first(wrapped));
        println(first(tag option[owned[int]].none()));
    }
}
```

```text
42
0
```

The original `data` has moved into `wrapped`, and `wrapped` has moved into
`first`. Neither binding can be treated as an available owner afterward.
Moving still does not release the allocation; the arena handles teardown.
This example assumes that a present allocation contains at least one element.
See the [tagged types reference](../reference/types/tagged-types.md) for details.

### Return a fresh array or buffer

A helper can build a new collection for the code that calls it. Write
`-> owned[int]` for a growable list of integers or `-> owned[buffer]`
for a byte buffer. The caller supplies storage automatically.

```helio
func readings() -> owned[int] {
    var values = alloc(0, 0);
    array_push(values, 12);
    values;
}

func label() -> owned[buffer] {
    val text = buffer_new();
    buffer_append(text, "total");
    text;
}

func main() {
    var values = readings();
    array_push(values, 8);
    val heading = label();
    buffer_append(heading, ": ");
    print(buffer_string(heading));
    println(values[0] + values[1]);
}
```
```text
total: 20
```

The final expression in each helper hands ownership to `main`. Both
collections remain valid, so the caller can append another number and
extend the label. The backing storage stays in the caller's arena.
A helper that forwards `readings()` can use the same return type.

“Fresh” means each result comes from a new automatic allocation. Every
return path must meet that rule. Returning an input handle, a slice, or a
collection created in a named local arena is an error. To return an array
of strings, pass a destination arena as shown in the next section.

**Practice.** Make `readings` accept a starting number with a default of
12. Return the empty list early for a negative input. In `main`, print
the list length before you index it and guard against a missing element.

### Let a function allocate in the caller's arena

Creating an arena inside a helper and returning a handle to its memory would
be unsafe: the arena would be destroyed as the helper returns. Instead, pass
an existing arena as a capability (permission to allocate there) and specify
which arena backs the returned handle with `in`.

```helio
func prepare(destination: arena, count: int) -> owned[int] in destination {
    alloc(destination, count, 14);
}

func main() {
    arena memory {
        val values = prepare(memory, 3);
        println(values.len);
        println(values[2]);
    }
}
```

```text
3
14
```

Read `-> owned[int] in destination` as "returns an owning handle to integers
whose storage belongs to the arena named by the `destination` parameter."
The function receives permission to allocate there, not responsibility for
destroying it. Its caller's `memory` arena survives the helper call, so the
result is valid until `memory` ends. This is checked at compile time.

The same capability can be forwarded through helper calls. If a function
uses an explicit return contract, that contract identifies one arena:

```helio
func build_result(scratch: arena, destination: arena) -> owned[int] in destination {
    val temporary = alloc(scratch, 2, 7);
    alloc(destination, temporary.len, temporary[0] * 3);
}

func main() {
    arena retained {
        arena temporary {
            val numbers = build_result(temporary, retained);
            println(numbers[1]);
        }
    }
}
```

```text
21
```

The two allocation lifetimes are independent. The result uses `retained`,
not `temporary`, and `build_result` cannot silently return a handle backed
by the wrong arena. An arena capability is not a first-class owner that can
be stored and returned freely. See the [transitive allocation](../examples/memory/transitive-arena-allocation.hlo)
and [multiple capabilities](../examples/memory/multiple-arena-capabilities.hlo)
examples for additional patterns.

Functions can take ownership of an `owned[T]` or read through a `view[T]`.
For a new collection, use a [fresh return](#return-a-fresh-array-or-buffer).
To allocate in a particular caller arena, name it with `in` as in the
[associated return example](../examples/memory/arena-associated-returns.hlo).
See also [passing a view](../examples/memory/arena-associated-parameters.hlo)
and [cleanup on scope exit](../examples/memory/arena_lifetimes_and_scope_exits.hlo).

### Lifetime mistakes and scope exits

Imagine storing an inner arena's allocation into an outer binding before the
inner arena ends. The outer binding could then refer to dead storage. Helio
rejects this escape unless you first [relocate the inner arena](05-d-advanced-arenas.md#promote-a-nested-arena-without-copying).
It is safe to copy an ordinary integer out of the arena before it ends.

```helio
func read_sample() -> int {
    arena scratch {
        val samples = alloc(scratch, 1, 7);
        return samples[0];
    }
}

func main() {
    println(read_sample());
    for i in 0..3 {
        arena iteration {
            val values = alloc(iteration, 1, i);
            if i == 1 { continue; }
            println(values[0]);
        }
    }
}
```

```text
7
0
2
```

The integer returned by `read_sample` is a value copy, not a pointer into the
destroyed arena. Each iteration gets a fresh arena; `continue` performs the
necessary teardown just like a normal block exit. `break` and `return` also
release arenas whose scopes they leave. Here are typical mistakes to avoid:

| Mistake | Why it is rejected |
| --- | --- |
| Access an owned handle after passing it to an owning parameter | The old name has been moved. |
| Write through `view[T]` | The view is read-only. |
| Store a view of a short-lived inner allocation in an outer binding | Its lifetime would be too short. |
| Return an owned handle tied to a function's local arena | That arena is reclaimed before the caller can use it. |
| Store a scoped handle in a fixed array or ordinary struct | Use an owner struct to carry the handle and its arena together. |

## Practice

- Pass the first half of an array to a function using a read-only view.
- Move the handle and read through the existing view. Then try reading the old handle and inspect the diagnostic.
- Write a helper that takes an arena and returns a newly allocated array with an `in` contract.

Next, [build and reuse byte buffers](05-c-buffers.md).
