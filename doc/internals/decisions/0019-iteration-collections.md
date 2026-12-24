# 0019 — Iteration storage for automatic collections

Accepted. Supersedes the function-only placement in
[0018](0018-local-collections.md) and shares the loop cleanup in
[0016](0016-iteration-text.md).

A handle and every slice of it must remain backed by live storage, even
when growth replaces an array's current allocation. Start each producer
at its enclosing iteration or function. Propagate producer identities
through checked assignments, branches, moves, tagged values and slices.
Each reachable binding requires storage at least as long-lived as the
loop enclosing its declaration. Select the shallowest of these depths.
This conservative union includes loop back edges and previous assignments.

Resolve mutable locals with uncertain lexical depth only after all
sources are known. Require automatic sources for a deferred escape.
Existing explicit capabilities and move checks remain authoritative.
No automatic collection may leave its function through a return or
propagated error. Calls that consume handles use the descriptor's arena.
A byte snapshot has its own text lifetime.

Use one private arena per selected scope. A condition belongs to the
iteration and range bounds belong to the enclosing scope. Replacing a
saved collection repeatedly can accumulate allocations in the outer arena.
