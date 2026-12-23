# `buffer_with_capacity`

`buffer_with_capacity(arena: lexical arena name, capacity: int) -> owned[buffer]`

Creates an empty growable buffer with requested initial capacity in an arena.
Negative capacity, excessive size, or allocation failure traps. Capacity is an
allocation hint, not buffer length.
