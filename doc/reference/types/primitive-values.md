# Primitive values

Helio primitives are `int` (signed 64-bit), `float` (double precision),
`bool`, `string` (immutable bytes), and `void`. There are no implicit
conversions. Integer overflow and division by zero trap; floats follow their
C99 runtime behaviour. Strings support concatenation, byte-order comparison,
and interpolation of primitive values.

See [expressions and operators](../concepts/expressions-and-operators.md).
