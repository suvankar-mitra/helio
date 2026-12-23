# `read_file`

`read_file(path: string) -> string`

Reads a whole binary file. The result preserves NUL bytes and lives until
process exit. A NUL in `path`, inability to seek/read/close, or allocation
failure traps. Relative paths use the process working directory.
