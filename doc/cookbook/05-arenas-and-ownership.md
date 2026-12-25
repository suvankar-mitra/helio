# 05 · Arenas, ownership, and views

Fixed arrays have a size known before the program runs. For a runtime size, use a growable array. Helio can supply an arena for local collections, or you can name one to control when its allocations are released.

## Understand an arena before using it

Think of an arena as a workspace for a particular task. Instead of allocating
several pieces of memory and remembering to free each one, you put them all in
an arena. When the task finishes, the workspace is discarded as a group.

```text
arena scratch starts
  scratch owns allocation A
  scratch owns allocation B
  owned handles and views access that storage
arena scratch ends
  A and B are reclaimed together
```

The `arena scratch { ... }` block establishes a *lexical lifetime*: the visible
region of source code in which the workspace is active. The compiler helps
prevent references from being used after its lifetime, and generated code
performs teardown. A garbage-collected runtime would typically identify
unreachable objects during execution; Helio instead releases the arena at
the appropriate scope exit, so there is no need to trace reachable objects.
Concatenation and interpolation inside an arena produce temporary strings
that are reclaimed with it. Outside an arena, Helio checks where the bytes
are used to decide when to release them.

### Print a temporary message

When you pass an interpolated string directly to `println` outside a loop,
Helio can tell that the printed message will never be needed again. If no
explicit arena is in scope, the function gets a private arena for those
messages. The two calls below share it. Returning from `report` releases it.

```helio
func report(id: int) {
    println("Processing $id");
    println("Finished $id");
}

func main() {
    report(7);
}
```

```text
Processing 7
Finished 7
```

Try storing the first message in a local binding and printing that binding.
Both messages still use the private arena. If you return the binding or a
slice of it, Helio can copy the bytes into storage supplied by the caller.

Run [local text and slices](../examples/memory/local-text.hlo) to see how
a local label can pass through another function and a slice. Change the
slice end from 3 to 2 and predict which printed lengths will change. The
lengths stay the same because the program measures the original label.

### Return a message to the caller

The function that calls `greet` knows how long it needs each greeting.
Helio passes that information to `greet` automatically. The first greeting
below survives the end of `scratch`. The other two are used only during
their own loop iterations.

```helio
func greet(name: string) -> string {
    "Hello, $name!";
}

func main() {
    var saved = "";
    arena scratch {
        saved = greet("Helio");
    }
    println(saved);
    for i in 0..2 {
        println(greet("guest $i"));
    }
}
```

```text
Hello, Helio!
Hello, guest 0!
Hello, guest 1!
```

Try changing the loop to build ten greetings. Each greeting goes directly
into the current iteration's storage. An ordinary function returning a
struct, fixed array, option or result can also return strings this way.
When a function explicitly promises a result `in` a named arena, that
promise still determines its lifetime.

### Keep a label after a loop

Helio can release temporary text after each trip through a loop. In this
[example](../examples/memory/iteration-text.hlo), the first message is
printed immediately. The second goes into `last`, a variable declared
outside the loop.

```helio
func main() {
    var last = "";
    for i in 0..3 {
        println("item $i");
        last = "saved $i";
    }
    println(last);
}
```

```text
item 0
item 1
item 2
saved 2
```

The printed message is released at the end of each iteration, including
when you use `continue` or `break`. Each replacement of `last` uses the
function's arena. Those bytes accumulate until the function returns.
Try moving `last` and the final print inside the loop. Both strings can
then be released together after each pair of messages.

## Choose between an array, an owned handle, and a view

These types solve different problems. In particular, a view is not an array
with its length omitted from the type declaration.

| Type | Length | What happens when passed to a function? |
| --- | --- | --- |
| `[int; 3]` | Fixed at compile time | Copies all three values. |
| `owned[int]` | Can grow and shrink | Moves the handle; the original binding cannot be used afterward. |
| `view[int]` | Chosen when sliced | Copies only the read-only access handle; both views refer to the same storage. |
| `arena` | Not a collection | Delegates access to allocate in the caller's arena. |

Use a fixed array for small, known-size value data. Use `owned[T]` for
arena-backed storage and `view[T]` when a function should read a portion of
that storage without taking ownership or copying the elements.

## Allocate a runtime-sized buffer

`alloc(arena_name, count, initial)` returns an `owned[T]` handle. Its initializer runs once, then is copied into each element. A `var` handle permits checked writes. Both owned handles and views have `.len` and checked reads. `slice(buffer, start, end)` creates a read-only `view[T]` over `[start, end)` without copying elements.

Start with [allocation and moves](../examples/memory/arena_allocation_and_owned_moves.hlo) and [views and subslices](../examples/memory/read_only_views_and_subslices.hlo).

## Grow a local collection

When you need a list only inside one function, let Helio provide the arena.
Start with an empty list, add a number, then build a label from bytes.

```helio
func main() {
    var values = alloc(0, 0);
    array_push(values, 42);
    val first = slice(values, 0, 1);
    val message = buffer_new();
    buffer_append(message, "answer");
    val line = buffer_with_capacity(0);
    buffer_append(line, buffer_string(message));
    println(buffer_string(line));
    println(first[0]);
}
```
```text
answer
42
```

In `alloc(0, 0)`, the first zero means no entries yet. The second tells
Helio that entries are integers. Use `var` so `array_push` can change the
length. The slice reads the first entry without copying it.

`buffer_new()` starts empty. Use `buffer_with_capacity(n)` when you can
estimate how many bytes you will append. A capacity of zero still allows
growth. Both handles can be `val` because appending changes the buffer
through the handle. `buffer_string` takes a snapshot.

For local use outside loops, Helio releases storage when the function exits.
Omitting the arena inside an explicit block still asks Helio to choose
the storage. Arrays may also hold strings or records containing strings.
You can return a [fresh owner](#return-a-fresh-array-or-buffer). Its slice
cannot be returned on its own.

**Practice.** Push another number before taking the slice. Change the
slice to include both entries and print their sum. Try reserving six
bytes for the label and check that the output stays the same.

### Keep text from an array

Imagine saving a label before editing a list. A slice follows changes
to the slots it covers. Reading one slot gives you a value you can keep.

```helio
func labels() -> owned[string] {
    var rows = alloc(0, "");
    for i in 0..3 {
        array_push(rows, "row $i");
    }
    rows;
}

func main() {
    var rows = labels();
    val first = slice(rows, 0, 2);
    val saved = first[1];
    rows[1] = "edited";
    array_pop(rows);
    println(saved);
    println(array_pop(rows));
}
```
```text
row 1
edited
```

The empty string tells Helio what each slot holds. Each push saves the
bytes of the new label so they survive the loop and the return from
`labels`. The same rule covers strings inside records, fixed arrays and
the active part of an option or result. The first pop removes row 2.
The next pop returns the edited label. Neither changes the saved string.
Repeated edits can consume space until the backing arena is released.
The usual restriction on pushing temporary text from an explicit arena
still applies.

**Practice.** Print `first[1]` just before the first pop. Explain why it
differs from `saved`.

### Reclaim temporary collections in a loop

Suppose you process one row at a time. Each row needs a list of numbers
and a label. You want to remember just the final label.

```helio
func main() {
    var last = "";
    for row in 0..3 {
        var numbers = alloc(0, 0);
        array_push(numbers, row * 10);
        val label = buffer_new();
        buffer_append(label, "row $row");
        last = buffer_string(label);
        println(numbers[0]);
    }
    println(last);
}
```
```text
0
10
20
row 2
```

The list and byte buffer are used only during one trip through the loop.
Helio releases their storage before the next trip. `buffer_string` copies
the bytes, so the saved string can survive independently.

If you save the list or a slice in a variable declared outside the loop,
Helio keeps its backing storage until the function exits. In nested loops,
saving a slice in a variable declared inside the outer loop keeps the data
until that outer iteration ends. Try the [row and column example](../examples/memory/iteration-collections.hlo).
A slice keeps its original storage when a list grows into a larger allocation.

**Practice.** Declare a variable before the loop with
`var saved = slice(alloc(0, 0), 0, 0);`. After each push, assign
`saved = slice(numbers, 0, 1);`. Print `saved[0]` after the loop.
The final reading is 20. Earlier allocations also stay until function exit,
so prefer saving a single number when you only need that number.

### Allocate using a size decided at runtime

Suppose you calculate how many readings you will need. A fixed array annotation
cannot use an arbitrary variable as its length, but `alloc` can take a computed
count. The initial value tells Helio what its element type is. Use
`array_push` and `array_pop` to change the length later.

```helio
func samples(count: int) {
    arena scratch {
        var readings = alloc(scratch, count, 0);
        for i in 0..readings.len {
            readings[i] = i * 10;
        }
        println("length: ${readings.len}");
        for i in 0..readings.len { println(readings[i]); }
    }
}

func main() {
    samples(2);
    samples(3);
}
```

```text
length: 2
0
10
length: 3
0
10
20
```

Each call creates its own arena and reclaims that arena when it returns.
`owned[int]` is the type for both calls even though their lengths differ.
The same bounds checks apply as for fixed arrays. A negative count or invalid
index traps; an allocation of zero elements can be used but has no valid index.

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

## Grow a typed array

Suppose a sensor reports readings until someone turns it off. You know
each reading is an integer, but you cannot predict how many will arrive.
Start with an empty array and push (add) each reading at the end. Here a
loop stands in for the sensor.

```helio
func main() {
    arena day {
        var readings = alloc(day, 0, 0);
        for i in 1..4 {
            array_push(readings, i * 10);
        }
        println("size ${readings.len}, capacity ${array_capacity(readings)}");
        val first = slice(readings, 0, 1);
        println(array_pop(readings));
        readings[0] = 12;
        println(first[0]);
        println(readings.len);
    }
}
```

```text
size 3, capacity 4
30
12
2
```

The first zero in `alloc(day, 0, 0)` asks for zero readings. The second
sets the element type to `int`. The loop adds 10, 20 and 30. Capacity is
the number of slots available before the next allocation. It grows from
zero to one, two and then four. Only the first three slots contain readings.
Index 3 would fail the bounds check even with room for four.

Popping removes and returns the last reading, 30. Check `readings.len > 0`
before popping if the input might be empty. Both push and pop need a
`var` because they change the length. They leave you in charge of the same
handle. Use a matching value type or the compiler will reject the push.
For strings, use persistent values such as literals. Pushing temporary
arena text directly is rejected.

The view sees 12 because the write still uses the same storage. Try moving
the slice up to just after the first push (split the loop into three
pushes). The second push needs more space and copies the readings. The old
view now prints 10. Take a fresh slice after growth to read current data.
See [array growth and views](../reference/builtins/array-push.md).

## Build text incrementally

Use `buffer_new()` for an empty byte buffer or `buffer_with_capacity(n)`
when you can estimate the size in bytes. To choose the arena yourself,
use `buffer_new(memory)` or `buffer_with_capacity(memory, n)`.
The following operations borrow the handle and leave it usable.
`buffer_push` and `buffer_append` add bytes. `buffer_clear` and `buffer_pop`
remove them. `buffer_len`, `buffer_capacity` and `buffer_string` read the buffer.
The handle itself remains move-only when assigned, returned,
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

### Reuse a growable buffer

When building a message incrementally, repeatedly concatenating strings can
retain earlier versions until the owning arena ends. A mutable byte buffer
can instead be reused, growing its arena-backed storage when it needs more
space. `buffer_push(buffer, byte)` takes a numeric byte, `buffer_append`
appends a whole string, `buffer_len` gives used bytes, and `buffer_capacity`
gives allocated capacity.

```helio
func main() {
    arena memory {
        val buffer = buffer_with_capacity(memory, 2);
        buffer_push(buffer, 72);
        buffer_append(buffer, "elio");
        println(buffer_len(buffer));
        println(buffer_capacity(buffer) >= buffer_len(buffer));
        val saved = buffer_string(buffer);
        println(buffer_pop(buffer));
        println(buffer_string(buffer));
        buffer_clear(buffer);
        buffer_append(buffer, "reused");
        println(buffer_string(buffer));
        println(saved);
    }
}
```

```text
5
true
111
Heli
reused
Helio
```

The byte for `H` is 72, the byte for `o` is 111. Capacity may exceed length, so
the program checks the relationship rather than assuming an exact growth
strategy. `buffer_clear` removes the logical contents without discarding the
current capacity. `buffer_string` copies the contents: `saved` stays `Helio`
even after the buffer changes. Here the buffer binding is a `val` because
the buffer builtins operate on its backing storage without replacing the
handle. An immutable handle is not the same thing as immutable buffer bytes.

Use byte buffers to assemble text and typed arrays to collect values such as
measurements or records. Both can reuse capacity within a short-lived arena.

### Build short-lived messages in an arena

Concatenation and interpolation inside an arena produce immutable strings that
belong to that arena. Use this for messages and labels needed only during one
task. You can print them or pass them to ordinary string parameters while the
arena is active; the compiler prevents saving them outside it.

```helio
func main() {
    arena message {
        val name = "Helio";
        val greeting = "hello, " + name;
        println("$greeting!");
    }
}
```

```text
hello, Helio!
```

The `greeting` bytes are released when `message` ends. A literal such as
`"Helio"` remains an ordinary static string. To keep built text after the
arena exits, construct it outside the arena instead.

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
rejects this escape unless you first relocate the inner arena, as shown below.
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

## Promote a nested arena without copying

Suppose an outer workspace should retain a successfully prepared result, but
you want to allocate that result in a separate inner workspace while working
on it. Without relocation you cannot retain the inner workspace's handles
after it ends. You could alternatively allocate directly in the outer arena,
but then temporary allocations would also remain there.

With `relocate(scratch, retained)`, the existing allocations of an active
inner arena are transferred to its immediately enclosing arena, without
copying their contents. The inner arena's name is consumed: it cannot be used
to allocate again. The enclosing arena now manages teardown for the promoted
allocations. This lets existing owned handles and views survive the original
inner block when transferred to an appropriate outer binding.

```helio
func main() {
    arena retained {
        var result = alloc(retained, 1, 0);
        arena scratch {
            val prepared = alloc(scratch, 3, 9);
            relocate(scratch, retained);
            result = prepared;
        }
        println(result.len);
        println(result[2]);
    }
}
```

```text
3
9
```

Read this carefully in order:

1. `retained` creates the long-lived workspace and an initial result handle.
2. `scratch` creates a separate inner workspace holding three integers.
3. `relocate` transfers **all** of `scratch`'s allocations into `retained`.
   It does not copy the integers, and is not a selective single-buffer move.
4. Assignment moves the promoted handle into the outer binding `result`.
   This is safe because the backing allocation now belongs to `retained`.
5. Leaving the inner block does not free the promoted allocation; leaving
   `retained` releases it along with the outer arena's other allocations.

Nested relocation requires a direct enclosing arena. A borrowed arena can
receive allocations but cannot be consumed. Existing views stay valid
and growable buffers subsequently allocate in
the destination arena. See [the relocation example](../examples/memory/arena-relocation.hlo)
and the [canonical contract](../reference/builtins/relocate.md).

## Transfer an arena between functions

Sometimes one function starts a batch of work and another decides when to
release its storage. Use an `arena_owner` to pass that responsibility along.
A borrow gives a block temporary access to the storage.

```helio
func prepare(pool: arena_owner) -> arena_owner {
    arena work in pool {
        val values = alloc(work, 2, 21);
        println(values[0] + values[1]);
    }
    pool;
}

func main() {
    val first = prepare(arena_new());
    val second = arena_new();
    arena_destroy(first);
    arena work in second {
        println("still alive");
    }
}
```

```text
42
still alive
```

1. `arena_new()` creates an empty arena. Passing it to `prepare` gives that
   function responsibility for cleanup.
2. `arena work in pool` borrows the arena. Use `work` for allocation. The
   name `values` ends with this block. Its storage stays in the pool.
3. The last line of `prepare` moves the pool back to the caller. The caller
   names it `first` and creates another arena.
4. `arena_destroy(first)` frees the older arena immediately. The newer one
   remains usable and is freed automatically when `main` finishes.

Moving or destroying `pool` inside its borrow gives “arena owner is borrowed”.
Wait until the closing brace. Moving `first` into another binding leaves
`first` unusable. Arrays and tagged values cannot hold owners. A move-only
struct can keep an owner together with its data.

## Move an arena with its data

Imagine a function that loads a batch of measurements. Its caller needs
both the storage and a way to find the measurements. Returning the owner
alone keeps the bytes alive but loses the array handle. Put both in a
struct so they travel together.

```helio

struct Dataset {
    pool: arena_owner,
    data: owned[int] in pool,
    first: view[int] in pool
}

func prepare() -> Dataset {
    val dataset_owner = arena_new();
    arena memory in dataset_owner {
        var items = alloc(memory, 2, 7);
        items[1] = 42;
        val first_item = slice(items, 0, 1);
        array_push(items, 9);
        return Dataset { pool: dataset_owner, data: items, first: first_item };
    }
}

func inspect(batch: Dataset) -> Dataset {
    println(batch.data[1]);
    println(batch.first[0]);
    batch;
}

func main() {
    val original = prepare();
    val received = inspect(original);
    println(received.data.len);
}
```

```text
42
7
3
```

1. `in pool` connects each handle to the owner field named `pool`. This
   tells the compiler which arena must keep those elements alive.
2. `prepare` builds the array and a read-only view inside the borrow.
   The view still sees the first element after the array grows.
3. The direct `return` ends the borrow and moves the owner together with
   its handles. In `pool: dataset_owner`, `pool` names the field and
   `dataset_owner` supplies its value. Allocating the array in a different
   arena makes the compiler reject the return.
4. `inspect(original)` consumes `original`. Read through `batch` inside
   the function and `received` after the call. Reading `original` again
   gives “use of moved owner struct”.
5. The final binding frees the arena when `main` finishes. You cannot
   destroy `received.pool` separately or take `received.data` out of the
   struct. Copy an individual number with `val n = received.data[0];`.

Finish mutations before returning the struct. The receiving code can read
the fields and move the entire struct. For text, use an `owned[buffer]`
field and read a copy with `buffer_string`. Arrays containing strings
cannot be transferred this way.

## Keep the totals and free the readings

Suppose you collect readings every day. You need the raw readings only
while calculating that day's total. The totals must survive the call to
`summarize` so that `main` can print the report.

```helio
struct Report {
    pool: arena_owner,
    totals: owned[int] in pool
}

func summarize() -> Report {
    val report_owner = arena_new();
    arena storage in report_owner {
        // The report needs these totals after summarize returns.
        var daily_totals = alloc(storage, 2, 0);
        for day in 0..daily_totals.len {
            arena scratch {
                // Simulate three readings for this day only.
                var readings = alloc(scratch, 3, 0);
                for hour in 0..readings.len {
                    readings[hour] = day * 6 + hour + 3;
                }
                for hour in 0..readings.len {
                    daily_totals[day] += readings[hour];
                }
            } // Free today's readings. The integer total lives in storage.
        }
        // End the borrow and move the owner and array handle together.
        return Report { pool: report_owner, totals: daily_totals };
    }
}

func main() {
    val report = summarize();
    for day in 0..report.totals.len {
        println("Day ${day + 1}: ${report.totals[day]}");
    }
} // Free the report's arena and its totals.
```

```text
Day 1: 12
Day 2: 30
```

1. **Borrow the report's storage.** `arena storage in report_owner` gives the
   function access to the arena owned by `report_owner`. The first argument to
   `alloc` determines where the array lives. Both totals start at zero.
2. **Process one day.** Each iteration creates a fresh lexical arena with
   `arena scratch`. The first day's readings are 3, 4 and 5. Adding them
   stores the integer 12 in `daily_totals[0]`. The report keeps no reference to
   the readings.
3. **Free the temporary data.** At the closing brace of `scratch`, Helio
   frees the readings. The next iteration starts with fresh storage for
   9, 10 and 11. Their sum, 30, goes into `daily_totals[1]`.
4. **Return the report.** In `pool: report_owner`, the local binding
   `report_owner` moves into the field `Report.pool`. The array handle
   `daily_totals` moves into `Report.totals`. Both scratch arenas are gone
   when `main` reads the totals. The report’s arena is freed when `main` ends.

Try moving `arena scratch` outside the day loop. The output stays the same,
but both days' readings now occupy memory until the loop finishes. Keeping
the arena inside the loop limits temporary storage to one day at a time.

[Run this example](../examples/memory/lexical-and-owned-arenas.hlo).

## Practice

Collect even numbers from 1 through 10 in a growable array. Pop them until
the array is empty. Predict their order and check whether capacity changes.

- Add a function that accepts a `Dataset` and returns the sum of its first two elements. Predict which binding is consumed.
- Borrow `first` again before destroying it. Allocate and print three integers.
- Allocate a runtime-sized array of integers and fill it with squares.
- Pass only the first half to a function using a read-only view.
- Try moving a handle and then accessing its old name. Read the diagnostic.
- Rewrite the allocation as a helper receiving an arena capability and
  returning its owned result with an `in` contract.
- Remove `relocate` from the promotion example and see why the compiler
  rejects the assignment. Restore it and verify the result survives the block.
