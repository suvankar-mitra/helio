# Primitive values

| Type | Representation | Literal examples |
| --- | --- | --- |
| `int` | Signed 64-bit integer; range −9223372036854775808 through 9223372036854775807 | `0`, `42`, `-7` |
| `float` | C99 `double` (double precision) | `2.0`, `3.14`, `1.25e1` |
| `bool` | Boolean | `true`, `false` |
| `string` | Immutable, length-tracked byte string | `"hello"`, `""` |
| `void` | No value | No literal |

## Numeric and logical values

`int` arithmetic checks overflow; integer division truncates toward zero,
and division or remainder by zero traps. Floating-point arithmetic follows
C99 runtime behaviour. Decimal digit sequences are integer literals;
floating-point literals include a decimal point with digits on both sides
or an exponent (for example `1e3`). A leading minus is a unary operator.
There are no implicit conversions, including between `int` and `float`.
Use [`float`](../builtins/float.md) to convert an `int` to `float`, or
[`int`](../builtins/int.md) to convert a `float` by truncating toward zero.
Conditions and logical operators require `bool`, not integer truth values.

### Integer limits

`int.min_value` is `-9223372036854775808` and `int.max_value` is
`9223372036854775807`. Both are compile-time `int` constants. Use them
without parentheses, for example to initialize a running minimum or maximum.
They are finite bounds and have no integer infinity semantics. Arithmetic
outside the range still traps on overflow. These properties belong to the
`int` type and cannot be assigned to.

See [integer limits](../../examples/basics/integer_limits.hlo).

### Floating-point limits

`float.max_value` is the largest finite positive `float`.
`float.min_value` is the most negative finite `float`, its negation.
On IEEE 754 binary64 systems these are approximately
1.7976931348623157e308 and -1.7976931348623157e308.
Both properties are compile-time `float` constants and take no parentheses.
The minimum is the lower bound, not the smallest positive representable value.
Floating-point infinities and NaN are outside these finite bounds.

See [floating-point limits](../../examples/basics/float_limits.hlo).

## Strings

Strings support concatenation, byte-order comparison, and interpolation of
primitive values. Their `.len` is the byte count, not the character count.
The content is immutable; a mutable binding may be assigned a new string.
Text inspection and parsing are provided by
[`text_byte`](../builtins/text-byte.md), [`text_slice`](../builtins/text-slice.md),
[`parse_int`](../builtins/parse-int.md), and
[`parse_float`](../builtins/parse-float.md).

## Void

`void` is the default return type of a function when no return type is
specified. A void function does not supply a value to its caller; `void`
cannot be used as the type of a stored value, an array element, or a struct
field. See [functions](../keywords/func.md).

## Examples

- [Primitive values and scopes](../../examples/basics/primitive_values_and_scopes.hlo)
- [Operators and short-circuiting](../../examples/basics/operators_and_short_circuiting.hlo)
- [String operations](../../examples/basics/string_operations_and_interpolation.hlo)

See also [expressions and operators](../concepts/expressions-and-operators.md).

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
