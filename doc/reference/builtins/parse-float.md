# `parse_float`

`parse_float(text: string) -> option[float]`

Parses complete C99 decimal floating syntax. Empty text, whitespace, embedded
NUL, trailing data, non-finite results, overflow, and underflow return `none`.

## Example

Use [`match`](../keywords/match.md) to get the `float` before multiplying it. The exponent in `"1.25e2"` means multiply by 100. A unit suffix makes the entire input invalid.

This prints `250` and then `invalid number` on separate lines.

```helio
func show(text: string) {
    match parse_float(text) {
        some(value) { println(value * 2.0); }
        none { println("invalid number"); }
    }
}

func main() {
    show("1.25e2");
    show("1.25kg");
}
```

[Complete example](../../examples/basics/text_inspection_and_parsing.hlo)
