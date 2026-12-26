# 0024 — Explicit, defaulted and ownership-aware type arguments

Accepted. Supersedes the inference-only and copyability restrictions in
[0022](0022-inferred-generic-functions.md) and
[0023](0023-generic-value-structs.md). Their concrete C99 specialization
design remains in force.

Call syntax can supply type arguments before the value argument list. The
parser distinguishes it from indexing by looking for a matching `]` followed
by `(`. Trailing type parameters can have concrete defaults. Call checking
binds explicit types first, infers remaining types from values, then applies
defaults. An unresolved parameter is an error. The concrete type tuple is part
of a function specialization's identity even when a parameter occurs only in
the result or in a local annotation.

Copyable values and move-only owners can instantiate generic functions. A
scoped owned handle or view may instantiate a function parameter only when its
generic type parameter is absent from the result type. This permits consuming
or reading the handle within the call without inventing a return lifetime.
The ordinary move and arena checks run on the concrete body. Arena
capabilities are excluded.

Generic structs may hold an owner directly. A scoped handle type argument is
allowed only when every use of its parameter is a direct field associated by
`in` with a concrete owner field. The instance then uses the ordinary owner
struct checks for field association, moves and cleanup. Unassociated scoped
fields and nested owner structs remain invalid. Generic scoped returns and
scoped type defaults await an explicit lifetime design.

Stage 0 and the hosted frontend share type storage, substitution and
specialization internment; both parser paths and both call checkers implement
the same rules. Bootstrap parity verifies their diagnostics and execution.
