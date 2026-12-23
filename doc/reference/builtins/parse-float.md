# `parse_float`

`parse_float(text: string) -> option[float]`

Parses complete C99 decimal floating syntax. Empty text, whitespace, embedded
NUL, trailing data, non-finite results, overflow, and underflow return `none`.
