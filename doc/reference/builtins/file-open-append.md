# `file_open_append`

`file_open_append(path: string) -> int`

Opens a binary file for append, creating it when needed. It returns an
identifier for [`file_write`](file-write.md); NUL paths and open failures trap.
