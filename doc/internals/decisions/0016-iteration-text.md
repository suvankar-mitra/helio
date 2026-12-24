# 0016 — Reclaim temporary text on iteration exit

Accepted. Supersedes the loop exclusion in [0015](0015-local-text.md).

Text that only serves one iteration can be reclaimed before the next
iteration begins. Record the outermost required lifetime across uses,
including aliases returned from calls and slices. A loop can produce
strings for several different destinations. Only loops selected as a
destination create an arena.

Condition expressions repeat and share storage with their body. Range
bounds execute once and use the enclosing lifetime. Save the unwind
boundary before pushing temporary storage, so a jump releases it together
with the body locals. The condition still resolves loop-control statements
against the enclosing loop. Explicit arenas retain their lexical identity.

Use the existing arena initializer and destructor. This incurs allocation
work on every marked trip. Chunk reuse is deferred. Repeated assignments
to longer-lived bindings can still accumulate bytes in the destination.
