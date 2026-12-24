# Views

A `view[T]` is a read-only, copyable window over arena-backed storage. Create
one with `slice`. It sees mutations through a writable owner, but cannot write
itself and cannot escape the backing arena's lifetime.

Slices retain their original storage and length across [array growth](../builtins/array-push.md).
