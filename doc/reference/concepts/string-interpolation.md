# String interpolation

Inside a string, `$name` inserts a binding and `${expr}` inserts an expression.
Only `int`, `float`, `bool`, and `string` may be interpolated. Use `\$` for a
literal dollar and `\\` for a literal backslash. Interpolation produces an
immutable string; format aggregates through a field or function first.

An active lexical arena or arena parameter takes precedence. Its lifetime
and escape rules apply to the result. See [scoped memory](arenas-and-lifetimes.md).

## Automatic text storage

Outside an explicit arena, Helio can place interpolations, concatenations
and string `+=` results in a private arena when their bytes stay within the
current function call. A local binding, comparison, length check or print
can use this storage. So can an argument to a function that only reads it.
Function storage is shared for one invocation and reclaimed on fallthrough,
return or error propagation. Recursive calls have separate storage.

A local slice shares the original bytes. Returning it from an ordinary
function can copy the selected bytes into [caller storage](#returned-text).
Concatenation also copies bytes, so its operands can be shorter lived.
Assigning a new value does not immediately free the old bytes.

The compiler also applies these rules to independent copies made by
`buffer_string` and data read by `read_file`, `read_line` and `file_read_line`.
These values remain independent of any explicit arena at the call site.

### Returned text

For an ordinary function returning a string, the caller supplies storage
based on where the result is used. This also applies to strings inside
copyable structs, fixed arrays, options and results. Source signatures,
argument order and default values are unchanged.

Direct concatenation and interpolation can build the final string in that
storage. Forwarding a call can pass the destination along. A literal can
use static storage. A returned parameter, local binding or slice may
require a byte-for-byte copy before the function exits. Only the active
payload of a tagged value is copied, including errors propagated by `?`.

An ordinary greeting printed in a loop can use iteration storage. A
greeting saved outside the loop can use the caller's function storage.
The [caller storage example](../../examples/memory/caller-text.hlo) shows
why calling inside an explicit block does not bind an ordinary result to
that block. An explicit [`in` contract](arenas-and-lifetimes.md#returning-arena-backed-storage)
still takes precedence.

The compiler uses process storage when a result may be retained through
a handle or its lifetime is uncertain. Results containing owners or scoped
handles keep their existing ownership and lifetime rules.

### Iteration storage

A loop with temporary text gets a private arena for each iteration. A
condition loop includes the condition in that arena and releases it even
when the test is false. A range evaluates both bounds once in the enclosing
scope. Normal completion, `break`, `continue`, `return` and error propagation
release all iteration arenas they leave.

A value assigned to a binding outside the loop must survive the iteration.
Its storage can belong to an enclosing iteration or to the function.
Keeping a slice also keeps its source alive. Replacing an outer binding
repeatedly can therefore consume memory proportional to the trip count.
An explicit arena continues to own its strings until its own lifetime ends.

See [keeping a label after a loop](../../examples/memory/iteration-text.hlo)
and [local text and slices](../../examples/memory/local-text.hlo).

## Example

This prints `tea: 3, paid=true`. `$item` inserts a binding directly. Braces let you evaluate an expression, including the explicit conversion from `int` to `float`.

```helio
func main() {
    val item: string = "tea";
    val count: int = 2;
    val price: float = 1.5;
    val paid: bool = true;
    println("$item: ${float(count) * price}, paid=$paid");
}
```
