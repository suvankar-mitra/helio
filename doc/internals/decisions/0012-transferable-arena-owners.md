# 0012 — Transferable arena owners

Accepted. Supersedes the lexical-only ownership restriction in
[0005](0005-lexical-arenas-and-scoped-handles.md) and the stack-order
assumption in [0006](0006-arena-relocation.md).

A function may create storage for a caller, and independent arenas may finish
in a different order from creation. Keep the allocation capability `arena`
lexically scoped. Add a distinct move-only `arena_owner` whose storage
survives a transfer. Each borrow introduces a fresh provenance identity.
The checker blocks access to the owner until that borrow ends.

A move clears the source pointer. Cleanup can therefore run on every exit
even when only one branch moved the owner. A doubly linked list lets the
runtime remove any active arena in constant time and reclaim remaining
arenas on process exit. The checker enforces lexical relocation relationships
independently of list order.

Containers that copy elements cannot preserve unique ownership. Keep owners
out of aggregates until the language defines field moves and destruction of
partially consumed aggregates. Existing scoped tagged payloads still follow
their move and depth checks.
