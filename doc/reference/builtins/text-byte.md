# `text_byte`

`text_byte(text: string, index: int) -> option[int]`

Safely returns a byte in `0..255` at a zero-based index. It returns `none` for
negative or one-past-end positions and preserves embedded NUL as `0`.
