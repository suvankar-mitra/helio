# `file_open_write`

`file_open_write(path: string) -> int`

Creates or truncates a binary file for [`file_write`](file-write.md), returning
its stream identifier. NUL paths and open failures trap. Close it explicitly.
