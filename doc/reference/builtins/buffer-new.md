# `buffer_new`

`buffer_new(arena: lexical arena name) -> owned[buffer]`

Creates an empty growable byte/text buffer in an arena. Buffer operation
arguments borrow the returned handle; the handle itself remains move-only.
