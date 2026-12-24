# `slice`

`slice(buffer: owned[T] | view[T], start: int, end: int) -> view[T]`

Returns a read-only, non-copying view over `[start, end)`. Bounds must satisfy
`0 <= start <= end <= buffer.len` or the program traps. Slicing does not move
an owner; the view remains limited by the backing arena lifetime.

See [growable arrays](array-push.md) for resizing and slice validity.
