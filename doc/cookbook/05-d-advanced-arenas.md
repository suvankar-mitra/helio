# 05D · Advanced arenas

Use a lexical arena for work that ends in one block. When data must survive that block, you can transfer the allocations to the enclosing arena or move an arena owner between functions. The first example shows when to choose relocation.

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

The generic `identity[T](value: T) -> T { value; }` from Chapter 03 can
transfer a `Dataset` as well. It creates a checked specialization for that
owner struct and consumes the caller's binding. In a generic struct, a field
such as `data: T in pool` may become an owned handle or view when `pool` has
the concrete type `arena_owner`. The complete
[generic owner example](../examples/functions/generic_owner.hlo) runs this
transfer and passes both `owned[int]` and `view[int]` to a generic `length`
function. `length` returns an `int`; a generic function cannot return a
scoped type parameter because the result has no arena association.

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

- Add a function that accepts a `Dataset` and returns the sum of its first two elements. Predict which binding is consumed.
- Borrow `first` again before destroying it. Allocate and print three integers.
- Remove `relocate` from the promotion example and see why the compiler
  rejects the assignment. Restore it and verify the result survives the block.

Continue with [math and algorithms](06-math-and-algorithms.md).
