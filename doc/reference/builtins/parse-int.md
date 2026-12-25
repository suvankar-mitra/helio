# `parse_int`

`parse_int(text: string) -> option[int]`

`text.parse_int` and `text.parse_int()` are equivalent calls. Both return
`option[int]` and preserve the behavior of `parse_int(text)`. The receiver is
evaluated once. These forms are the initial built-in extension support;
user-defined extensions are still planned.
For now, `.parse_int` selects this builtin even if a struct or module defines
a member named `parse_int`; avoid that member name until general extension
resolution is implemented.

Parses a complete decimal integer, including an optional leading sign. Empty
text, whitespace, embedded NUL, trailing data, and out-of-range values return
`none` rather than trapping.

## Example

Pass a string such as `"41"`. The result is an [`option[int]`](../keywords/option.md). Use [`match`](../keywords/match.md) to get the integer before doing arithmetic. `some(value)` binds it only inside that branch. `none` lets you handle bad input without confusing it with zero.

This prints `42` and then `invalid number` on separate lines.

```helio
func show(text: string) {
    match parse_int(text) {
        some(value) { println(value + 1); }
        none { println("invalid number"); }
    }
}

func main() {
    show("41");
    show("41px");
}
```

[Complete example](../../examples/basics/text_inspection_and_parsing.hlo)
[Receiver forms](../../examples/basics/parsing_extensions.hlo)

## Choosing a conversion

- `"+007"` yields `some(7)`. Leading zeros keep their decimal meaning.
- `" 7"`, `"7.0"`, `"0x7"` and `"9223372036854775808"` yield `none`.
  The signed range is −9223372036854775808 through 9223372036854775807.
- For decimal fractions or exponents, use [parse_float](parse-float.md).
  If you already have a float, [int](int.md) discards its fractional part.

Inside a function returning `option[int]`, use [`?`](../keywords/propagation.md)
to return `none` immediately on failure. Only a successful parse reaches
the multiplication.

```helio
func double_digit(text: string) -> option[int] {
    val n = parse_int(text)?;
    if n < 0 || n > 9 { return tag option[int].none(); }
    tag option[int].some(n * 2);
}
```

See [early returns and custom errors](../../examples/recoverable-errors/fallible_early_return.hlo).
