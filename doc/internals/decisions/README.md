# Architecture Decision Records

These retrospective ADRs record durable decisions evidenced by the repository. They distinguish implementation evidence from historical motivation: absent a contemporaneous discussion, rationale is explicitly inferred. They are not language specifications or a roadmap.

| ADR | Status | Summary |
| --- | --- | --- |
| [0001](0001-c99-compilation-target.md) | Accepted | Emit portable C99 and use the system C compiler. |
| [0002](0002-progressive-self-hosting.md) | Accepted | Grow hosted passes while retaining a C seed. |
| [0003](0003-static-typing-and-bindings.md) | Accepted | Use explicit static types with immutable-by-default bindings. |
| [0004](0004-fixed-arrays-and-specialization.md) | Accepted | Keep arrays fixed-size and specialize open array parameters. |
| [0005](0005-lexical-arenas-and-scoped-handles.md) | Accepted | Use lexical arenas, moves, and views instead of GC. |
| [0006](0006-arena-relocation.md) | Accepted | Promote an inner arena into its enclosing owner without copying. |
| [0006](0006-semicolons-and-tail-returns.md) | Accepted | Require statement terminators while allowing block tail values. |
| [0007](0007-ergonomic-calls-and-strings.md) | Accepted | Support interpolation, named arguments, and constant defaults. |
| [0008](0008-recoverable-errors.md) | Accepted | Model expected failures as tagged values and propagation. |
| [0009](0009-bootstrap-parity.md) | Accepted | Treat Stage 0–2 parity as a compiler correctness invariant. |
| [0010](0010-minimal-dependency-portability.md) | Accepted | Keep build/runtime dependencies small and target POSIX hosts. |
| [0011](0011-growable-owned-arrays.md) | Accepted | Grow owned arrays while preserving the storage captured by slices. |
| [0012](0012-transferable-arena-owners.md) | Accepted | Separate movable arena ownership from scoped allocation access. |
| [0013](0013-owner-structs.md) | Accepted | Check and move associated handles together with one arena owner. |
| [0014](0014-function-text.md) | Accepted | Reclaim direct print interpolations at function exit. |
| [0015](0015-local-text.md) | Accepted | Infer function-local storage for ordinary strings. |
| [0016](0016-iteration-text.md) | Accepted | Reclaim local text on every loop exit. |
| [0017](0017-result-text.md) | Accepted | Pass a caller-selected arena for ordinary text results. |
| [0018](0018-local-collections.md) | Accepted, loop placement superseded by [0019](0019-iteration-collections.md) | Use function storage for local collections. |
| [0019](0019-iteration-collections.md) | Accepted | Place automatic collections using owner and view lifetimes. |
| [0020](0020-fresh-results.md) | Accepted | Supply caller storage for fresh owned returns. |
| [0021](0021-collection-text.md) | Accepted | Preserve text across automatic collection stores and reads. |
| [0022](0022-inferred-generic-functions.md) | Accepted, inference and copyability restrictions superseded by [0024](0024-explicit-and-owned-generics.md) | Infer type parameters and specialize checked functions. |
| [0023](0023-generic-value-structs.md) | Accepted, resource restriction superseded by [0024](0024-explicit-and-owned-generics.md) | Compose type parameters through arrays, tags and value structs. |
| [0024](0024-explicit-and-owned-generics.md) | Accepted | Add explicit and defaulted type arguments with guarded owner and scoped handle specialization. |
| [0025](0025-syntax-only-multiple-returns.md) | Accepted for primitive leaves | Use signature-only return shapes and shape-specific C99 result structs. |

When a decision materially changes, add a new ADR that supersedes the old one; do not rewrite accepted history.
