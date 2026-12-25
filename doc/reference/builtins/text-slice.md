# `text_slice`

`text_slice(text: string, start: int, end: int) -> option[string]`

Safely returns the half-open byte interval `[start, end)`. It returns `some`
only for `0 <= start <= end <= text.len`; equal endpoints give `some("")` and
invalid bounds return `none`.

The slice borrows its source locally. An ordinary function returning the
slice can [copy the selected bytes into caller storage](../concepts/string-interpolation.md#returned-text).

## Example

Skip the first byte and stop before byte 4. This prints `ell`. Changing the end to 6 prints `invalid range`.

```helio
func main() {
    match text_slice("Hello", 1, 4) {
        some(part) { println(part); }
        none { println("invalid range"); }
    }
}
```

[Complete example](../../examples/basics/text_inspection_and_parsing.hlo)
