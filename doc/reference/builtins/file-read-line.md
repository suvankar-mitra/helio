# `file_read_line`

`file_read_line(file: int) -> option[string]`

Reads the next line from a read stream. Its line and EOF rules match
[`read_line`](read-line.md). A closed, invalid, or write-only identifier traps.

The returned bytes follow the [automatic text storage rules](../concepts/string-interpolation.md#automatic-text-storage).
