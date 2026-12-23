# `buffer_push`

`buffer_push(buffer: owned[buffer], byte: int) -> void`

Appends one byte. `byte` must be in `0..255`: an invalid integer literal is a
compile error, while an invalid dynamic value traps. The operation borrows the
handle and may grow arena-backed storage.
