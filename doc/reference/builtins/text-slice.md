# `text_slice`

`text_slice(text: string, start: int, end: int) -> option[string]`

Safely returns the half-open byte interval `[start, end)`. It returns `some`
only for `0 <= start <= end <= text.len`; equal endpoints give `some("")` and
invalid bounds return `none`.

The slice borrows its source locally. An ordinary function returning the
slice can [copy the selected bytes into caller storage](../concepts/string-interpolation.md#returned-text).
