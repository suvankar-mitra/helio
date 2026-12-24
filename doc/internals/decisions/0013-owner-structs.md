# 0013 — Move an arena with its associated handles

Accepted. Supersedes the blanket aggregate restriction in
[0012](0012-transferable-arena-owners.md).

Moving an owner alone preserves storage but gives the receiver no handle
to an existing allocation. A struct can package a single owner and handles
whose `in` annotations identify that field. The checker resolves field
relationships after parsing all declarations so forward references cannot
hide move-only values in copyable containers.

Only the owner initializer in a direct struct return can consume a borrowed
owner. Each associated handle must identify a capability borrowing that
exact owner symbol. The return ends the borrow. Ordinary lexical arenas
keep their existing lifetime and relocation rules.

Ownership transfers clear the source owner slot. Copies of the other C
fields are harmless because the checker rejects subsequent source use.
Read-only projections keep handles inside the struct and allow checked
element reads. Replacing a struct releases its old allocation after the
replacement has been evaluated. Construction and call argument temporaries
also participate in early-exit cleanup.

This design avoids partial moves and per-field destruction. Nested owner
structs, multiple owners, and independently movable handle fields require
additional rules. Arrays containing strings would also require tracking
the lifetime of the bytes referenced by each element.
