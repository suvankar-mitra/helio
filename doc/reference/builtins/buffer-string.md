# `buffer_string`

`buffer_string(buffer: owned[buffer]) -> string`

Copies the current buffer bytes into an immutable runtime-owned string. The
copy remains valid after later buffer mutations and after the buffer's arena
exits. The operation borrows the handle.
