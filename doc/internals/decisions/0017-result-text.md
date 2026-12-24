# 0017 — Caller-provided result arenas

Accepted. Extends [0015](0015-local-text.md) and [0016](0016-iteration-text.md).

A caller knows whether it will print an ordinary string immediately, keep
it across iterations or return it again. Let that demand choose the storage
for the result. This also covers text leaves of copyable fixed arrays,
structs, options and results.

Compute eligibility across all checked functions before planning any calls.
The C signature gains a leading borrowed `HArena *`. The compiler bundle,
entry point, native calls, explicit result contracts and shapes containing
resources keep their existing ABI. In particular, C calls into the hosted
checker, parser and emitter do not need new arguments.

Direct constructors and forwarding calls receive the destination. Copy
borrowed text, local aliases and active tagged payloads before cleanup.
Implicit error propagation copies its error payload before unwinding.
A callee never destroys the destination. Retention through a separate side
effect remains an independent reason to keep the argument alive.

A null destination selects process storage for unknown or retained results.
This can retain bytes until exit. Copying an aggregate may also allocate
once per active text leaf, even when two leaves alias the same input.
No object graph traversal or implicit owner transfer is introduced.
