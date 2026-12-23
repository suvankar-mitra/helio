# `file_open_read`

`file_open_read(path: string) -> int`

Opens an existing binary file for [`file_read_line`](file-read-line.md),
returning its stream identifier. NUL paths and open failures trap. Close the
identifier with [`file_close`](file-close.md).
