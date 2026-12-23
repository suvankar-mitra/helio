# `view[T]`

The type of a copyable, read-only view of arena-backed elements. It has `.len`
and checked read indexing. Construct it with `slice`; it does not keep its
arena alive and cannot be written through. See [views](../concepts/views.md).
