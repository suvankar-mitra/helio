# `buffer_clear`

`buffer_clear(buffer: owned[buffer]) -> void`

Sets the logical length to zero while retaining allocated capacity for reuse.
It borrows the handle and does not erase or free backing storage.
