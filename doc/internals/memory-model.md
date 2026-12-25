# Memory model implementation

After type checking and aggregate layout, `plan_function_storage` analyzes
each concrete body. `demand_text` propagates lifetime requirements backwards
from uses to definitions. A parameter may supply a returned alias, be retained by a
store, or both. A caller passes its demand through returned aliases and
always preserves retained arguments. The hosted `native_text_use` policy
and seed equivalent classify audited native calls. Unknown natives and
recursive call edges conservatively retain arguments.

Binding flags grow monotonically across visits. Each pass recomputes
placement for all producers, including both arms of a branch. Text-bearing
aggregates share a demand across their fields. Projected stores through
fields or indexes retain their inputs. A failed `?` can return an error
payload even when the success value never escapes. Calls at analysis
depth 32 are conservative. After 64 passes without convergence the whole
function keeps ordinary text in process storage and conservatively retains
its parameters. Define `HELIO_TEXT_REPORT` when compiling the checker to
print producer locations, selected lifetimes, placement reasons and binding
sources to stderr after convergence.

On the first visit, `collection_flow` connects local constructors to bindings,
moves, branch results and slices. A worklist propagates each source once per
node or symbol, including across loop back edges. These sets describe possible
local producers. An empty set gives no proof of automatic storage. Explicit
constructors still pass their arena operand directly. Automatic constructors
start at the enclosing iteration depth or zero for the function. The hosted
checker records omitted arenas with `compiler_check_automatic_collection`.
After propagation, the shallowest binding reached by each producer sets
its placement. A second traversal selects the corresponding loop or
function and checks deferred local escapes against the full producer set.
Analysis fallback uses function storage. [ADR 0021](decisions/0021-collection-text.md)
explains how automatic stores and dynamic reads copy active text leaves.

Explicit arena identity remains separate from placement. A marked function
pushes one `CLEAN_FUNCTION` entry below its owners and lexical arenas. The
emitter passes that destination only to selected producers. Normal cleanup
destroys it last. See [ADR 0015](decisions/0015-local-text.md) and the
[implementation plan](automatic-memory-plan.md).

## Loop storage

`TextDemand` pairs escape flags with the shallowest required loop depth.
Bindings start at their declaration depth. Joining uses takes the minimum
depth and unions flags. A returned alias propagates the caller’s demand.
Each selected producer identifies its destination loop by AST node, so
code generation can find an outer iteration even inside a nested loop.

`loop_body` registers a synthetic cleanup entry after saving the jump
boundary. Fallthrough destroys body locals first, then iteration storage.
Continue jumps past that cleanup after unwinding to the same boundary.
See [ADR 0016](decisions/0016-iteration-text.md).

## Result storage

After type layout, `contains_resource` excludes owners and scoped handles
even when nested. Eligible functions set `result_arena` before the first
call-graph walk. `TEXT_TO_RESULT` flows through return expressions,
conditional branches and constructors. For a final producer it selects
`TEXT_RESULT`. For a borrowed value the checker marks `copy_result` and
analyzes the input as a local use. Other retaining uses of a binding still
participate in the same demand analysis.

C declarations and definitions use the same signature emitter. Calls
evaluate source arguments once, bind named slots and supply defaults as
before. The leading `h_result_text` argument is a borrowed pointer, outside
the Helio parameter list and cleanup stack. Calls can pass the current
function arena, an enclosing iteration, their own result pointer or NULL.

For an alias the emitter saves the value once. It copies text fields, emits
a loop for fixed arrays and checks tags before reading active payloads.
A propagated error follows the same copy rule before early return. See
[ADR 0017](decisions/0017-result-text.md).

## Explicit arenas

Helio uses lexical arenas, not a garbage collector. The normative rules are [arenas and lifetimes](../reference/concepts/arenas-and-lifetimes.md), [ownership and moves](../reference/concepts/ownership-and-moves.md), and [views](../reference/concepts/views.md).

`arena name { ... }` becomes an `HArena *` initialized and destroyed around its lexical block. `alloc` returns an `owned[T]` handle represented at runtime by `HView`; `slice` produces a read-only `view[T]`. The checker uses `Symbol.origin_depth`, `Symbol.arena`, and move state to reject use-after-move and values that would escape their arena. An explicit `in parameter` contract ties the result to a named arena.

At runtime `HArena` owns linked allocation chunks. `h_arena_alloc` handles alignment and chunk growth; `h_arena_destroy` frees all chunks at block exit. `HView` carries base pointer, element count, element size, capacity and arena pointer. Runtime indexing/slicing checks bounds; C codegen uses the owning or read-only accessor according to the checked source operation.

An `arena_owner` has an independent lifetime. A borrowing block binds a
capability whose `borrow_source` points to the owner symbol. Lookup rejects
access to that symbol while the capability remains in scope. Result contracts
propagate both the caller’s arena identity and its origin depth. Only an
owned lexical arena may be consumed by `relocate`. See [ADR 0012](decisions/0012-transferable-arena-owners.md).

## Owner structs

The seed and hosted parsers record `in` on fields. Both checkers move field
initializers and use the same C validation of owner identity and projection
contexts. The C emitter clears the source owner field and tracks the
destination field for cleanup. See [ADR 0013](decisions/0013-owner-structs.md).

## Growable arrays

See the [Phase 5 implementation plan](automatic-collections-plan.md) for automatic collection allocation.

The seed checker and hosted `check_array_call` enforce the same rules for
mutating a named owner and reading capacity. C lowering evaluates the
pushed value into a typed temporary before passing its address and the
owner address to `h_array_push`. Pop copies into a typed result temporary.
Only the mutable owner descriptor changes. Arena forwarding redirects new
allocations after relocation. See [ADR 0011](decisions/0011-growable-owned-arrays.md).

## Fresh owned results

[ADR 0020](decisions/0020-fresh-results.md) reserves a separate result mode
for plain owned signatures. Both checkers postpone freshness checks until
concrete specializations have been checked. The shared planner validates
the producer set of each return, marks its sources for caller placement
and resolves recursive groups to a fixed point before emission. A function
needs a concrete constructor or proven forwarding source and a path to
return without completing an unproven call.

The leading `HArena *h_result_owned` is borrowed. Caller placement supplies
the function arena, an enclosing iteration or the caller's own result
pointer. Only the descriptor is returned. Local cleanup excludes this
pointer, and text-copy helpers never process the owned result.
