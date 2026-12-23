# `text_slice`

`text_slice(text: string, start: int, end: int) -> option[string]`

Safely returns the half-open byte interval `[start, end)`. It returns `some`
only for `0 <= start <= end <= text.len`; equal endpoints give `some("")` and
invalid bounds return `none`.
