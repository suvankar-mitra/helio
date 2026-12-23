# Structs

Structs are named, non-recursive value types declared with
[`struct`](../keywords/struct.md). Their names can be used as types in
bindings, function parameters and returns, array elements, and other structs.
Different struct declarations define different types, even when their fields
have identical names and types.

## Construction and access

Declare uniquely named fields with their types. A struct must have at least
one field. Fields cannot have type `void` or a scoped type, and recursive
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

Structs copy on assignment, calls, and returns. Writable fields require a
`var` root; parameters and `val` bindings do not permit field mutation.
Structs have no equality operators. Use individual fields for comparisons.

## Examples

- [Struct fields and value copies](../../examples/aggregates/struct_fields_and_value_copies.hlo)
- [Array of structs](../../examples/aggregates/array_of_structs.hlo)
