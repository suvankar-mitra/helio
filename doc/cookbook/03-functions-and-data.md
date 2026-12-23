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

## Store a fixed-size sequence

An array type is `[T; N]`, and `[first, second]` infers an array literal.
Read its length with `.len` and index from zero. An index outside `0..len`
traps. Use a `var` root to replace an element. Arrays have no equality
operator and their size is part of their type.

```helio
func main() {
    var scores = [3, 4, 5];
    scores[1] = 9;
    println("${scores.len} scores; middle: ${scores[1]}");
}
```

```text
3 scores; middle: 9
```

The [array example](../examples/aggregates/fixed_arrays_and_value_copies.hlo)
shows nested arrays and copies.

## Model a value with a struct

Declare a top-level `struct` with named, non-empty fields. Construct it by
naming every field exactly once. A `var` struct permits writable fields;
fields of a `val` are not writable. Structs can contain arrays and other
non-recursive value structs, but not `void`, scoped handles, or themselves.

```helio
struct Point { x: int, y: int }

func main() {
    var point = Point { x: 2, y: 3 };
    point.x += 1;
    println(point.x + point.y);
}
```

```text
6
```

Read [struct fields and copies](../examples/aggregates/struct_fields_and_value_copies.hlo)
and [arrays of structs](../examples/aggregates/array_of_structs.hlo) for
complete examples. The [function](../reference/keywords/func.md),
[array](../reference/types/arrays.md), and
[struct](../reference/keywords/struct.md) pages are the authoritative syntax
references.

