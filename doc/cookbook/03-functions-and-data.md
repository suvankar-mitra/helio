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

### Return several values

When a helper computes several small results, put their types in a return
shape. The caller uses a matching pattern to give each result a name. A nested
shape groups related results; `_` discards a result you do not need.

```helio
func measure(n: int) -> (int, (bool, float)) {
    return (n + 1, (n > 0, 3.5));
}

func forward(n: int) -> (int, (bool, float)) {
    return measure(n);
}

func main() {
    val (count, (ready, _)) = forward(4);
    println(count);
    println(ready);
}
```

```text
5
true
```

`measure` returns three primitive results in a nested shape. `forward`
passes the whole result directly to its caller. The call runs once, and the
pattern names its first two leaves. A multiple return function needs an
explicit `return`; its final expression cannot supply the shape. Return
shapes currently accept only `int`, `float`, and `bool`, and the nesting must
match at the call site. Try replacing `(count, (ready, _))` with `(count,
ready)` to see the shape error. See the
[multiple return example](../examples/functions/multiple_returns.hlo) and
[reference](../reference/concepts/tuple-assignment.md) for assignment and
placement rules.

### Reuse a function, including from itself

A parameter is the input name declared in a function; an argument is the value
you pass when calling it. Calls have their own local bindings. Recursion is a
function calling itself, with a base case that eventually stops the calls.

```helio
func factorial(n: int) -> int {
    if n <= 1 { return 1; }
    n * factorial(n - 1);
}

func main() {
    println(factorial(0));
    println(factorial(5));
}
```

```text
1
120
```

For a nonnegative input, `factorial(5)` waits for `factorial(4)`, and so on,
until the base case returns `1`. Multiplications then finish as calls return.
Large inputs may overflow or exhaust the native stack; this teaching example
assumes small nonnegative integers.

### Reuse one function for several types

When a helper only passes a value through, declaring a separate version for
`int`, `string`, and other types repeats the same logic. Put a type parameter
in square brackets after the function name. `T` stands for the type inferred
from the argument at each call:

```helio
func identity[T](value: T) -> T {
    value;
}

func main() {
    println(identity(42));
    println(identity("hello"));
}
```

```text
42
hello
```

The first call creates an `int` version; the second creates a `string`
version. Both are checked before native compilation. If a type parameter
appears in two parameter positions, both arguments must have exactly the
same type. The compiler can also infer `T` from a fixed array:

```helio
func first[T](values: [T; 2]) -> T { values[0]; }

func main() {
    println(first([5, 6]));
    println(first(["red", "blue"]));
}
```

```text
5
red
```

`[T]` also accepts different fixed lengths while inferring the element
type. Once you learn about options and results in Chapter 04, you can use
`option[T]` and `result[T, E]` in generic function signatures. Generic type
parameters can appear in returns and local annotations as well. Write type
arguments at a call when you want to choose them yourself. You can give a
trailing type parameter a default:

```helio
func seven[T = int]() -> T { 7; }
func identity[T](value: T) -> T { value; }

func main() {
    println(seven());
    println(seven[int]());
    println(identity[string]("hello"));
}
```

```text
7
7
hello
```

The two `seven` calls both select `int`: the first uses the default, and the
second names it explicitly. `seven` cannot infer `T` from a value because it
takes no arguments. Without the default, its caller would have to write a
type argument. `identity[string]` must receive a string; the explicit type
argument is checked against the value. Defaults apply after inference, so
`identity[T = int]` can still infer `string` from a string argument.

Copyable values and move-only arena owners or owner structs may be passed to
generic functions. Owners transfer to the callee, so the original binding
cannot be read afterward. A function can also take a scoped owned handle or
view as a generic argument when its result does not contain that type. The
handle stays tied to its original arena; an owned handle moves into the call.
Chapter 05 shows this with a complete program. The
[generic functions reference](../reference/concepts/functions-and-calls.md#generic-functions)
has the current limits, and the [example](../examples/functions/generic_identity.hlo)
shows a recursive generic call. As practice, write a `first[T]` function
that accepts two `T` values and returns the first; then try calling it with
two different types and read the compiler diagnostic.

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

### Make calls self-explanatory

For a function with several parameters of the same type, named arguments can
prevent confusion. A default is a fallback value used only if that argument
is omitted. Positional and named arguments can also be combined.

```helio
func rectangle(width: int, height: int = 10) -> int {
    width * height;
}

func main() {
    println(rectangle(3));
    println(rectangle(3, height: 4));
    println(rectangle(height: 5, width: 2));
}
```

```text
30
12
10
```

Try omitting `width`, repeating `width`, or supplying an unknown name: the
compiler rejects the call. Defaults are constant expressions, not a place to
run setup code. See [functions and calls](../reference/concepts/functions-and-calls.md).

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

### Bounds checking protects memory

For three elements, `scores[3]` is outside the array, even though `3` is its
length. A negative index is invalid too. Bounds checking occurs when you use
an index: Helio stops with a runtime error rather than reading or overwriting
unrelated memory. To handle a possibly invalid index without trapping, check
it first.

```helio
func show_at(values: [int; 3], index: int) {
    if index >= 0 && index < values.len {
        println(values[index]);
    } else {
        println("outside array");
    }
}

func main() {
    val scores = [10, 20, 30];
    show_at(scores, 2);
    show_at(scores, 3);
    show_at(scores, -1);
}
```

```text
30
outside array
outside array
```

If you remove the check, calling `show_at(scores, 3)` traps. In [Chapter 04](04-io-and-errors.md)
you will learn to return `option[int]` instead of printing an error.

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
views introduced in [Chapter 05](05-b-ownership.md). A view is not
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

Think of `[int]` as telling the compiler: "the elements must be integers, but
generate a function for each fixed length I actually pass." An invocation with
`[1, 2, 3]` specializes for `[int; 3]` and an invocation with `[10, 20, 30, 40]`
specializes for `[int; 4]`. Calls with the same shape reuse the specialization.
An array of floats is not accepted, and there is no general-purpose generic
type parameter or dynamic collection behind this syntax. The size is known
when code is generated, not passed as an extra runtime length argument.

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

### Copies are independent values

This is easy to miss if you come from a language where an assignment can
copy a reference to an object. A struct assignment copies its fields. Changing
one copy does not change the other.

```helio
struct Point { x: int, y: int }

func shifted(point: Point) -> Point {
    var copy = point;
    copy.x += 10;
    copy;
}

func main() {
    val original = Point { x: 1, y: 2 };
    val moved_point = shifted(original);
    println(original.x);
    println(moved_point.x);
}
```

```text
1
11
```

These ordinary structs copy their values. [Chapter 05](05-d-advanced-arenas.md#move-an-arena-with-its-data)
introduces move-only structs for carrying dynamic storage and its owner.

### Make a reusable value struct

A generic struct uses a type parameter for one or more fields. Supply the
actual type in brackets when constructing it. A function can then infer that
type from a boxed value:

```helio
struct Box[T] { value: T }

func unbox[T](box: Box[T]) -> T { box.value; }

func main() {
    val count = Box[int] { value: 12 };
    val color = Box[string] { value: "blue" };
    println(unbox(count));
    println(unbox(color));
}
```

```text
12
blue
```

`Box[int]` and `Box[string]` are separate value types. Their fields still
copy like those of ordinary structs. Type arguments may include other
copyable generic structs, arrays, options, and results. Define a generic
struct before using it in the same file; public generic structs can be used
through a module name. A bare `Box` is incomplete. A declaration such as
`struct Box[T = int] { value: T }` lets you write `Box[] { value: 12 }` to
use the default. An `arena_owner` type argument makes a concrete generic
struct move-only. A generic field may also hold a scoped handle if it says
`in pool` and the struct has a concrete `pool: arena_owner` field.
[Chapter 05](05-d-advanced-arenas.md#move-an-arena-with-its-data)
explains this ownership rule. See the
[struct rules](../reference/types/structs.md#generic-value-structs) and the
[nested example](../examples/aggregates/generic_value_structs.hlo).
As practice, define `Pair[A, B]` with two fields, then construct
`Pair[int, string]` and read both fields.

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

