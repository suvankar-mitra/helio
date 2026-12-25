# 05A · Collections and automatic storage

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

## Allocate a runtime-sized array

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
You can return a [fresh owner](05-b-ownership.md#return-a-fresh-array-or-buffer). Its slice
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

## Practice

- Allocate an array of a calculated size and fill it with squares.
- Collect even numbers from 1 through 10 in a growable array. Pop them until the array is empty. Predict their order and check whether capacity changes.

Next, [pass a view or move a handle](05-b-ownership.md).
