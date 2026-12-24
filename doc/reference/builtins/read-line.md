# `read_line`

`read_line() -> option[string]`

Reads stdin's next line. It returns `some(line)` for data and `none` at clean
EOF. It removes one trailing newline but preserves all other bytes, including
a preceding carriage return and a final unterminated line. Read failure traps.

The returned bytes follow the [automatic text storage rules](../concepts/string-interpolation.md#automatic-text-storage).
