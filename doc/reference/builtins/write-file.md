# `write_file`

`write_file(path: string, content: string) -> void`

Creates or truncates a binary file and writes all content bytes, including
NULs. NUL paths and I/O failures trap; a failed write can leave a partial or
truncated target. Relative paths use the process working directory.
