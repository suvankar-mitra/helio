# 03 · Functions and value data

Functions organize a program into typed operations. Arrays and structs are
ordinary value data: assigning them, passing them, or returning them copies
their elements. This chapter covers fixed-size data; runtime-sized buffers
come later with arenas.

## Define and return from functions

Write `func name(parameters) -> result { ... }`. Parameters are typed and
immutable. Omit `-> result` for `void`. A non-void function may use
`return expression;` or end with a correctly typed expression followed by
`;`. A `return;` is for a void function. Functions may call themselves and
may refer to functions declared later in the file.

```helio
func twice(value: int) -> int {
    value * 2;
}

func main() {
    println(twice(21));
}
```

```text
42
```

The [function returns example](../examples/functions/explicit_and_final_expression_returns.hlo)
shows explicit returns and an early void return; [fibonacci](../examples/functions/recursive_fibonacci.hlo)
shows recursion.

## Supply named arguments and defaults

Parameters may have constant defaults. At a call site, give positional
arguments first, then optional named arguments. Names can appear in any order;
the compiler rejects duplicate, unknown, or missing arguments. Explicit
arguments run once in source order, then omitted defaults run in declaration
order. Defaults cannot call a function or capture a parameter or local name.

```helio
func greeting(name: string = "world", count: int = 1) -> string {
    "hello $name ($count)";
}

func main() {
    println(greeting());
    println(greeting(count: 2, name: "Helio"));
}
```

```text
hello world (1)
hello Helio (2)
```

See the [named argument example](../examples/functions/named_and_default_arguments.hlo)
for evaluation order. Builtins accept positional arguments only.

## Understand fixed-size arrays

An array stores several values of the same type under one name. For example,
three exam marks can be stored in a single `[int; 3]` instead of three
individual `int` bindings.

Read `[T; N]` as an array of `N` elements of type `T`:

| Array type | Meaning | Example literal |
| --- | --- | --- |
| `[int; 3]` | Three integers | `[10, 20, 30]` |
| `[float; 2]` | Two floating-point numbers | `[1.5, 2.5]` |
| `[bool; 2]` | Two boolean values | `[true, false]` |
| `[string; 2]` | Two strings | `["red", "blue"]` |
| `[[int; 2]; 2]` | Two arrays, each containing two integers | `[[1, 2], [3, 4]]` |

The semicolon separates the element type from the length in the type
annotation. Commas separate the actual values in an array literal. The length
is part of the type: `[int; 3]` and `[int; 4]` are different types.

## Create, read, and update arrays

You can annotate the type explicitly or let Helio infer it from the literal.
Use `.len` to find the number of elements, and use square brackets to read or
write one element. Indexing starts at zero, so the valid indices of a
three-element array are `0`, `1`, and `2`. An invalid index stops the program
with a runtime diagnostic.

```helio
func main() {
    var scores: [int; 3] = [3, 4, 5];
    scores[1] = 9;
    for i in 0..scores.len {
        println(scores[i]);
    }
    println(scores.len);
}
```

```text
3
9
5
3
```

An array declared with `val` cannot have its elements replaced. A `var`
array allows element updates, but its length cannot change. The compiler
rejects a literal with mixed element types or the wrong length. Arrays are
not directly printable; print their elements or format them individually.

## Pass and return arrays in functions

Use exactly the same array type syntax in a parameter or return type as in
a binding. The caller must provide a matching element type and length.

```helio
func sum(values: [int; 3]) -> int {
    var total = 0;
    for i in 0..values.len {
        total += values[i];
    }
    total;
}

func replace_first(values: [int; 3], replacement: int) -> [int; 3] {
    var copy = values;
    copy[0] = replacement;
    copy;
}

func main() {
    val numbers = [10, 20, 30];
    val revised = replace_first(numbers, 99);
    println(sum(numbers));
    println(numbers[0]);
    println(revised[0]);
}
```

```text
60
10
99
```

This demonstrates **value semantics**: passing an array to a function or
assigning it to another binding copies its values. Function parameters are
immutable, so `replace_first` creates a mutable copy and returns that copy.
Changing the copy does not change the caller's array. This differs from a
reference-based array in languages such as Java.

When the length is known only at runtime, use the arena-backed buffers and
views introduced in [Chapter 05](05-arenas-and-ownership.md). A view is not
an implicit conversion from a fixed array.

## Accept several fixed lengths

Most functions should name the exact array size they need. When the same
algorithm works for any fixed length, write `[T]` in a function parameter.
Helio creates a concrete version of that function for each array shape used by
the program. This keeps `.len`, indexing, and ordinary array-copy behaviour
just as predictable as `[T; N]`; it does not turn the parameter into a view or
runtime-sized collection.

```helio
func show_total(values: [int]) -> int {
    var total = 0;
    for i in 0..values.len { total += values[i]; }
    total;
}

func main() {
    println(show_total([1, 2, 3]));
    println(show_total([10, 20, 30, 40]));
}
```

```text
6
100
```

Use `[T]` only for direct function parameters. Local bindings, struct fields,
and return types still use a concrete `[T; N]`. A function called with many
different shapes can add code to the executable, so use this form when its
convenience is worth the extra specializations. The [array reference](../reference/types/arrays.md)
defines the exact matching and specialization rules; run the complete
[length-independent parameter example](../examples/aggregates/length_independent_parameters.hlo)
to see it in practice.

## Use nested arrays

Think of a two-dimensional array as an array whose elements are themselves
arrays. `grid[1][0]` selects the first element in the second row.

```helio
func main() {
    var grid: [[int; 2]; 3] = [[1, 2], [3, 4], [5, 6]];
    grid[1][0] += 7;
    println(grid.len);
    println(grid[0].len);
    println(grid[1][0]);
}
```

```text
3
2
10
```

For the exact array rules, see [fixed-size arrays](../reference/types/arrays.md)
and the [array example](../examples/aggregates/fixed_arrays_and_value_copies.hlo).

## Model a value with a struct

Arrays group values of one type; structs group related values using named
fields that can have different types. A struct declaration introduces a new
type, which you can then use in variable declarations, parameters, arrays,
and return types.

```helio
struct Product {
    name: string,
    quantity: int,
    available: bool,
}

func main() {
    var item: Product = Product { name: "Notebook", quantity: 2, available: true };
    item.quantity += 1;
    println(item.name);
    println(item.quantity);
    println(item.available);
}
```

```text
Notebook
3
true
```

Use the type name followed by named field initializers to construct a struct,
and use `.` to access a field. Every declared field needs a value. As with
arrays, `val` prevents field updates, and struct assignment and function calls
copy the value.

## Combine arrays and structs

```helio
struct Point { x: int, y: int }

func main() {
    val points: [Point; 2] = [Point { x: 1, y: 2 }, Point { x: 3, y: 4 }];
    println(points[1].x);
    println(points[1].y);
}
```

```text
3
4
```

Read [struct fields and copies](../examples/aggregates/struct_fields_and_value_copies.hlo)
and [arrays of structs](../examples/aggregates/array_of_structs.hlo) for
complete examples. The [function](../reference/keywords/func.md),
[array](../reference/types/arrays.md), and
[struct](../reference/types/structs.md) pages are the authoritative syntax
references.

## Practice

- Write a function that returns the largest element of an `[int; 3]`.
- Change its parameter to `[int; 4]` and update the caller.
- Create a struct for a student and store two students in an array.

Next, learn how to represent values that may be absent or operations that
may fail in [Chapter 04](04-io-and-errors.md).

