# 0014 — Private function storage for printed messages

Accepted for Phase 1. Extends [0007](0007-ergonomic-calls-and-strings.md).

The built-in `println` consumes its argument synchronously. Its final
interpolated message cannot escape through that call. When no source arena
is visible, allocate these messages in one private arena per invocation.
Exclude loops to avoid accumulating repeated allocations in a long-running
function. A qualifying print in a conditional incurs arena setup even when
that branch is skipped. Functions without qualifying sites pay no setup cost.

Keep placement separate from source-level arena identity. Synthetic storage
participates only in cleanup, so it cannot become a relocation target or
change the lifetime of returned text. Reuse the existing runtime helpers and
unwind paths. Tests inspect generated destinations and live allocation lists
before exit cleanup. Broader lifetime inference remains deferred.
