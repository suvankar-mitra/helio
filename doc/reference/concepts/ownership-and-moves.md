# Ownership and moves

An `owned[T]` handle has exactly one usable owner. Passing, assigning, binding,
or returning it transfers that ownership and leaves the old name moved. The
checker rejects any later read. Moving a handle does not free its arena-backed
storage; the arena still governs lifetime.

[Move-only structs](../types/structs.md#move-only-owner-structs) keep the
owner and its associated handles together across function boundaries.

A separate [arena_owner](../types/arena-owner.md) transfers responsibility
for releasing the entire arena. Borrow it to allocate, then end the borrow
before passing it on or calling [arena_destroy](../builtins/arena-destroy.md).
