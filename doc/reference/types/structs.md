# Structs

Ordinary structs are named, non-recursive value types declared with
[`struct`](../keywords/struct.md). Their names can be used as types in
bindings, function parameters and returns, array elements, and other structs.
Different struct declarations define different types, even when their fields
have identical names and types.

## Construction and access

Declare uniquely named fields with their types. A struct must have at least
one field. Ordinary fields cannot have type `void` or a scoped type. Recursive
value layouts are rejected. A struct literal supplies every field exactly
once by name; field order in the literal need not match the declaration.
Access a field using `value.field`.

```helio
struct Point { x: int, y: int }

func shift(point: Point) -> Point {
    var copy = point;
    copy.x += 1;
    copy;
}

func main() {
    val start = Point { x: 2, y: 3 };
    val end = shift(start);
    println(end.x);
}
```

## Value semantics

Ordinary structs copy on assignment, calls, and returns. Writable fields require a
`var` root; parameters and `val` bindings do not permit field mutation.
Structs have no equality operators. Use individual fields for comparisons.

## Move-only owner structs

One `arena_owner` field makes a struct move-only. Any number of `owned[T]`
or `view[T]` fields can name that field with `in`. The association uses the
field name, independent of declaration order. Only these handle fields
accept an `in` clause. Unassociated scoped fields remain invalid.

```helio
struct Dataset { pool: arena_owner, data: owned[int] in pool }

func prepare() -> Dataset {
    val owner = arena_new();
    arena work in owner {
        val items = alloc(work, 2, 42);
        return Dataset { pool: owner, data: items };
    }
}

func main() {
    val batch = prepare();
    println(batch.data[1]);
}
```

### Construction and transfer

Construct associated fields in a struct literal directly following `return`
inside the [owner borrow](arena-owner.md#access-and-lifetime). Initialize
the owner field with the named owner. This return ends the borrow and
transfers cleanup responsibility. A local literal cannot consume a borrowed
owner while its borrow continues. Each associated handle must have proven
provenance from that exact borrow. A handle from another arena, even one
with the same element type, is rejected. A lexical arena cannot supply the
owner field.

Binding, assigning, passing or returning the complete struct moves it.
A moved binding cannot be read again. The last live binding frees the
arena on scope exit, including early exits. Replacing a live `var` frees
the previous arena after evaluating the replacement. Moving the struct
preserves allocation addresses and existing slices.

### Access and restrictions

- Bind the struct before reading it. Read array and view elements with
  checked indexing or query `.len`. Owned arrays support `array_capacity`.
  For an `owned[buffer]` field use `buffer_len`, `buffer_capacity` or
  `buffer_string` to obtain an independent string.
- Field access is read-only. Finish writes before transfer. The owner and
  handles cannot be extracted, independently destroyed or replaced. An
  index expression cannot consume or replace the struct being indexed.
- Associated array and view elements cannot contain strings, whose backing
  bytes could expire with the arena. Use a byte buffer for text.
- Owner structs cannot be nested or placed in fixed arrays, dynamic arrays,
  views, options or results. Ordinary structs keep their value semantics.

See the [runnable example](../../examples/memory/arena-owner-struct.hlo).


## Examples

- [Struct fields and value copies](../../examples/aggregates/struct_fields_and_value_copies.hlo)
- [Array of structs](../../examples/aggregates/array_of_structs.hlo)
