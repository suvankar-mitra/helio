# `buffer_append`

`buffer_append(buffer: owned[buffer], text: string) -> void`

Appends every byte of `text`, including NUL bytes. It borrows the handle and
may grow storage in the same arena.
