# `text_byte`

`text_byte(text: string, index: int) -> option[int]`

Safely returns a byte in `0..255` at a zero-based index. It returns `none` for
negative or one-past-end positions and preserves embedded NUL as `0`.

## Example

Index 1 selects the second byte. This prints `66`, the byte value of `B`. An index of 2 would take the `none` branch.

```helio
func main() {
    match text_byte("AB", 1) {
        some(byte) { println(byte); }
        none { println("outside text"); }
    }
}
```

[Complete example](../../examples/basics/text_inspection_and_parsing.hlo)
