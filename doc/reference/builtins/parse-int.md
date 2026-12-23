# `parse_int`

`parse_int(text: string) -> option[int]`

Parses a complete decimal integer, including an optional leading sign. Empty
text, whitespace, embedded NUL, trailing data, and out-of-range values return
`none` rather than trapping.
