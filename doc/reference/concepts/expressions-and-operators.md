# Expressions and operators

Helio supports `+ - * / %`, comparisons, `== !=`, `&& || !`, assignment `=`,
and compound `+=`/`-=`. Operators require compatible types; `&&` and `||`
short-circuit. Operands and call arguments evaluate left-to-right. `if` and
`match` may produce values. See the [operator example](../../examples/basics/operators_and_short_circuiting.hlo).

Primitive equality includes strings; arrays and structs do not have equality
operators. String comparisons use byte order and `+` concatenates strings.
