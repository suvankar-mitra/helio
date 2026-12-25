# Views

A `view[T]` is a read-only, copyable window over arena-backed storage. Create
one with `slice`. It sees mutations through a writable owner, but cannot write
itself and cannot escape the backing arena's lifetime.

Slices retain their original storage and length across [array growth](../builtins/array-push.md).

A slice of an [automatic local array](../types/scoped-handles.md#automatic-local-storage)
can outlive an inner arena block within the function. It cannot be returned.

Saving a slice or subslice in an outer loop keeps the backing array in
that outer iteration. Moving the owner or growing the array does not
invalidate the saved slice. See [nested loops](../../examples/memory/iteration-collections.hlo).

Reading a string through a view saves its current value. The saved text
can outlive the array, even when a later write changes what the view sees.
See [saving a label](../../examples/memory/collection-text.hlo).
