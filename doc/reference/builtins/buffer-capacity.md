# `buffer_capacity`

`buffer_capacity(buffer: owned[buffer]) -> int`

Returns currently allocated byte capacity. It borrows the handle and does not
transfer it. Capacity can grow after pushes or appends.
