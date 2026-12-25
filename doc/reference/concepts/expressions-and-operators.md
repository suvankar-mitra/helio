# Expressions and operators

Helio supports `+ - * / %`, integer bitwise `~ & ^ | << >>`, comparisons, `== !=`, `&& || !`, assignment `=`,
and compound `+=`/`-=`. Operators require compatible types; `&&` and `||`
short-circuit. Operands and call arguments evaluate left-to-right. `if` and
`match` may produce values. See the [operator example](../../examples/basics/operators_and_short_circuiting.hlo).

Primitive equality includes strings; arrays and structs do not have equality
operators. String comparisons use byte order and `+` concatenates strings.

Bitwise operators require two `int` operands (or one for prefix `~`). Their
precedence, from high to low, is arithmetic, shifts, ordering, equality,
`&`, `^`, `|`, `&&`, and `||`. `<<` and `>>` require a count from `0` through
`63`; invalid counts trap. Left shifts that cannot be represented by `int`
also trap. Right shift is arithmetic: it preserves the sign bit.

## Example

The left side of `&&` is false, so Helio skips the division by zero and prints `false`.

```helio
func main() {
    val count = 0;
    println(count != 0 && 12 / count > 1);
}
```
