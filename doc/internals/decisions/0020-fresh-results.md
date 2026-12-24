# 0020 — Caller storage for fresh owned results

Accepted. Extends [0019](0019-iteration-collections.md) and uses the leading
destination parameter introduced in [0017](0017-result-text.md).

Treat an ordinary owned result without an explicit lifetime as a promise
to produce fresh storage. Check the promise after all concrete bodies
are typed. Every possible returned producer must be an automatic
constructor or another fresh call. Recursive forwarding needs a path to
a constructor. Explicit capabilities and incoming owners cannot establish
freshness. Views and scoped tagged results keep their existing contracts.

Each call is a producer in the caller. Forward the borrowed destination to
return sources, and place unrelated temporaries by their own lifetimes.
The destination must be live even for an empty result. Return the descriptor
before local cleanup, without copying backing bytes or destroying the
borrowed arena. This can retain superseded allocations until the caller's
scope ends. Text-bearing elements remain outside this decision.
