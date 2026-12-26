# Fixed-size arrays

## Syntax

An array type is `[T; N]`, where `T` is the element type and `N` is a
positive integer literal in the range 1 through 2147483647 (actual storage
must also fit the native platform). For example, `[int; 3]` is an array of
three integers. The element type and length both participate in type identity.

An array literal is a non-empty list of expressions such as `[1, 2, 3]`.
All elements must have the same type. The literal infers its element type
and length; any annotation must match both. Arrays cannot contain `void`
or scoped values. Nested arrays and arrays of value structs are supported.

## Indexing and mutation

Arrays have a static size available through `.len`. Index expressions
must have type `int`. Indexing is zero-based and bounds-checked at runtime;
negative indices and indices greater than or equal to the length trap.
Replacing an element requires a `var` root. No operation resizes a fixed array,
and arrays have no equality operators.

## Parameters, returns, and value semantics

Assignments, function calls, and returns copy arrays (including nested
value data). Parameters declare an ordinary array type, for example
`func first(values: [int; 3]) -> int`. A call with `[int; 2]` or
`[float; 3]` is a type mismatch. Parameters are immutable, so mutation
requires a separate mutable local binding.

### Length-independent parameters

Function parameters may instead use `[T]`. This is not a runtime-sized
array: it is a compile-time specialization marker. At each call, Helio
requires a concrete `[T; N]`, checks the element type exactly, and creates
or reuses a concrete function for the full tuple of argument types. Thus
`.len` remains a compile-time-known fixed length and calls still copy array
values. There is no pointer decay, hidden allocation, length metadata, or
implicit conversion to [`view[T]`](scoped-handles.md).
`T` may itself be a function type parameter, so `[T]` can infer both the
element type and the concrete array length from a call.

```helio
func sum(values: [int]) -> int {
    var total = 0;
    for i in 0..values.len { total += values[i]; }
    total;
}
```

`[T]` is allowed only as a direct function parameter type. It is rejected in
local annotations, fields, and return types. Each distinct concrete argument
tuple can add generated C code; recursive calls are supported when they reuse
an existing concrete signature, while runaway specialization is rejected.

```helio
func changed(values: [int; 2]) -> [int; 2] {
    var copy = values;
    copy[1] = 9;
    copy;
}

func main() {
    val original = [3, 4];
    val revised = changed(original);
    println(original[1]);
    println(revised[1]);
}
```

The original still contains `4`; the returned array contains `9`.

## Runtime-sized collections

Use [scoped handles](scoped-handles.md) to allocate runtime-sized storage
and read it through a view. Fixed arrays cannot implicitly become views;
[`slice`](../builtins/slice.md) accepts an owned handle or another view.

## Examples

- [Fixed arrays and value copies](../../examples/aggregates/fixed_arrays_and_value_copies.hlo)
- [Array of structs](../../examples/aggregates/array_of_structs.hlo)
- [Length-independent parameters](../../examples/aggregates/length_independent_parameters.hlo)

For runtime growth use [owned arrays](../builtins/array-push.md).
