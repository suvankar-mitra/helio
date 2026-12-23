# `buffer_pop`

`buffer_pop(buffer: owned[buffer]) -> int`

Removes and returns the final byte as an `int` in `0..255`. It borrows the
handle. Popping an empty buffer traps.
