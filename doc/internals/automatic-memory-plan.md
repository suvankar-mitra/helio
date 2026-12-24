# Automatic memory management implementation plan

**Phases 1–4 implemented.** See [function storage](decisions/0014-function-text.md), [local text](decisions/0015-local-text.md), [iteration storage](decisions/0016-iteration-text.md) and [caller-provided results](decisions/0017-result-text.md). The sections below record the implementation sequence. See the [current memory model](memory-model.md) and [arena rules](../reference/concepts/arenas-and-lifetimes.md).

[Phase 5 — automatic allocation for dynamic collections](automatic-collections-plan.md) is proposed. It covers omitted arena arguments, loop placement, fresh owned results and text-bearing elements.

Phases 1–4 cover ordinary strings. The following sections preserve their original implementation sequence and acceptance criteria. The current compiler still requires explicit arenas for dynamic collections. No phase adds a collector, reference counts or new public lifetime syntax.

## Compatibility contract

1. Run today's checker first. Preserve source arity, named/default arguments, moves, alias checks, result contracts, diagnostics and source spans. Never repair a rejected explicit escape by copying it.
2. For concatenation and interpolation preserve the current nearest visible arena, including borrowed blocks and capability parameters. Preserve the exact result identity selected by `in parameter`, even when two arguments alias. An implicit arena is invisible to name lookup, borrowing, relocation and the immediately enclosing owner rule.
3. A lexical arena at a **call site** does not change the callee's visible capabilities. A previously ordinary returned string can still be assigned outside that block. Choose storage from the result's uses. Never blindly pass the caller's current explicit arena.
4. Keep the lifetime of snapshots independent of their inputs. In particular, `buffer_string` can survive mutation and destruction of its buffer. Keep literals and argument storage unchanged. Preserve the native and compiler bridge ABI.
5. If a shorter lifetime cannot be proved safe, retain the existing process allocation for that site and record why in a test-only placement report. Never introduce a new source error for an existing valid program. Count these fallbacks so a passing output test cannot hide a leak regression.

## Phase 1 — Function storage and cleanup

**Change 1A.** In `stage0/helio.h` add internal placement metadata to checked nodes and usage flags to functions and loops. Represent legacy, explicit, function, iteration and result destinations separately from `Node.arena` and `origin_depth`. Use stable node IDs or traversal order for deterministic emission. Start all ordinary sites at legacy.

Run a shared planning walk after checking concrete bodies, including array specializations, before emitting signatures. Use C for AST storage and traversal shared by both stages. Put placement policy in `compiler/checker.hlo` with a small seed equivalent in `stage0/checker.c` and bridge accessors alongside `h_compiler_check_temporary_text`. Cross-check seed and hosted decisions on identical inputs. Keep `temporary_text`, `check_temporary_text` and `check_escape` responsible for explicit provenance.

**Change 1B.** In `stage0/codegen.c` extend `ArenaScope` with a cleanup kind. Push one compiler-owned `HArena *` per marked activation before body locals. Reuse `h_arena_init`, `h_arena_destroy` and `teardown`. Keep synthetic entries out of `text_arena`. Never register a borrowed result pointer for destruction. Restore codegen state between functions. Emit no initialization for unmarked functions.

Audit `block`, explicit returns, discarded tails and the propagation failure branch. Evaluate the result exactly once into surviving storage **before** teardown. Saving an `HString` descriptor alone does not preserve its bytes. Start with one pilot case, a direct interpolation passed to `println` outside loops and explicit contexts. Leave all other sites unchanged.

**Gate.** Inspect emitted C for zero implicit arenas in arithmetic-only functions, one per marked activation, balanced destruction on fallthrough, early return, tail return and propagation, and reverse cleanup order with nested owners. Run recursive calls under a memory checker where available.

## Phase 2 — Ordinary temporary strings

**Change 2A.** Build a backwards demand analysis over checked expressions. Track producer sets through binding reads, assignments, branch and match joins, block tails, and slices. Union demands across all uses of a mutable binding. Iterate loop edges to a fixed point or conservatively mark unresolved sites legacy. Treat field, array, tagged payload and indexed stores as escaping until their retention is modeled. Use `Type.contains_text` to include nested text. Inspect compound string assignment separately because it allocates during lowering.

| Use of ordinary text | Initial demand |
| --- | --- |
| Print, comparison, length, formatting operand | Enclosing temporary scope |
| Local binding | Union of all subsequent uses |
| Outer binding written inside loop | At least the binding's lifetime |
| Slice or other borrowed projection | Propagate all uses to the source |
| Returned bytes or unknown retaining call | Legacy until a safe destination is available |
| Store through a handle, native callback or unknown alias | Legacy unless proven non-retaining |

Whitelist audited non-retaining builtins. For user calls, start conservative and add parameter summaries for read-only use, returned aliases and retained arguments. Unknown recursive cycles retain the conservative answer. Do not shorten a source just because a local descriptor went out of scope.

**Change 2B.** Feed the chosen target to the seed binary and interpolation emitters and hosted `emit_binary` and `emit_interpolation` in `compiler/codegen_c.hlo`. Reuse `h_concat_in` and `h_interpolate_in` in `runtime/helio_rt.h`. Preserve operand evaluation order and the existing formatting scratch buffers. Audit `read_file`, fallible file reads and `buffer_string` separately. Add destination-aware variants only after testing errors, lengths, embedded NULs and snapshot independence. Keep their old paths until then. Never allocate a process string merely to copy it into scratch.

**Gate.** Test local concatenation, interpolation chains, reassignment, both branch outcomes, slices, aggregate returns and caller retention. Confirm ordinary returned text still survives function exit before phase 4. Verify explicit temporary return and outer-assignment negatives still fail before C compilation.

## Phase 3 — Iteration storage

**Change 3A.** Give each marked `N_LOOP` and `N_RANGE` its own demand scope. Keep range bounds in the enclosing scope. Include condition temporaries for conditional loops, including the final false evaluation. Propagate values used across iterations to the nearest sufficiently long-lived enclosing region. Explicit destinations always retain their original lifetime.

**Change 3B.** In `stage0/codegen.c`, capture `loop_labels` and its cleanup boundary **before** pushing iteration storage. Initialize inside the generated C loop before evaluating the condition. On false, destroy iteration storage before the generated break. Emit normal cleanup in `loop_body` after body-local cleanup and before the continue label. Existing break and continue jumps must unwind to the saved boundary and skip normal cleanup. Return and propagation unwind all owned scopes. Restore the outer emission stack even for a stopping body. Start with destruction per iteration. Benchmark chunk reuse separately.

```helio
func main() {
    var last = "";
    for i in 0..1000 {
        println("item $i");
        last = "saved $i";
    }
    println(last);
}
```

The printed temporary belongs to the iteration. The saved string must survive the loop and print `saved 999`. Function allocation of every replacement is safe but can grow linearly. Do not claim bounded memory for this case. Reclaiming overwritten values needs a separate design.

**Gate.** Test zero trips, nested loops, repeated continue, break, early return, propagation and allocating conditions. Compare 1,000 and 100,000 iterations of a print-only loop with stdout redirected. Require bounded peak live bytes and no increase in process text allocations attributable to the loop. Test the retained-value example separately.

## Phase 4 — Caller-provided result storage

**Change 4A.** Start with ordinary user functions returning exactly `string`. Compute eligibility before declarations so recursion, forward calls and specializations agree. Exclude natives, entry points, internal compiler modules called from C, and explicit result contracts. Audit direct `h_f_*` calls in `stage0/` before changing any internal signature. Keep generated compiler bridge functions on their old calling convention and old return storage until separately migrated.

In `stage0/codegen.c` update `signature` for declarations and definitions and `call` for invocations together. Prepend a hidden `HArena *` after source argument binding, outside the source parameter list. Preserve evaluation order. For a legacy destination use a nullable result target with a runtime dispatcher selecting the existing process helper. Never pass NULL directly to an arena allocator.

```helio
func greet(name: string) -> string {
    "Hello, $name!";
}

func main() {
    var message = "";
    arena scratch {
        message = greet("Helio");
    }
    println(message);
}
```

Here the caller supplies its function arena. The callee constructs the result there. The explicit block still owns its own allocations. For `println(greet("Helio"))` inside a loop the caller supplies iteration storage instead.

**Change 4B.** Route final concatenations and interpolations directly into the result target. Forward it through tail calls and both branches of value expressions. Keep intermediate formatting in local storage. Return literals directly. For a borrowed parameter, slice or local with ambiguous provenance, copy bytes into the result destination before cleanup using a length-aware helper, unless lifetime is proven sufficient. Preserve explicit escape errors. A result copy cannot fix retention through another side effect, so keep argument retention analysis independent.

**Change 4C.** Extend to text-bearing value structs, fixed arrays, options and results only after scalar parity. Walk active payloads, including propagated errors, and plan each text leaf. Preserve moves and avoid copying owner fields. Keep unsupported shapes entirely on legacy paths, including their producers. Test both direct construction and forwarding. General dynamic collection placement remains deferred.

**Gate.** Check direct return, parameter identity, slice, recursive forwarding, named/default calls, multiple callers, mixed explicit and ordinary allocations, and tagged success/error paths. Inspect C for a single destination allocation on the direct greeting path. Verify repeated print-only calls in a loop remain bounded.

## Verification and rollout

- Before changing code, capture baseline output and diagnostics with `make test` and `make bootstrap-check`. Add focused fixtures to `tests/suite.sh` and run both commands at every phase. Compare seed and hosted emitted C for new fixtures and verify Stage 1–2 fixpoint. Update intentional emission snapshots only after inspecting the differences.
- Under a test-only runtime define, count arena creation/destruction, live and peak chunk bytes, and process text allocations. Sample before process-exit cleanup, which can mask missed destruction. Exercise generated C with ASan/UBSan when available. Keep instrumentation out of normal output.
- Retain the existing memory examples and negative tests unchanged as compatibility fixtures. Include multiple capability aliases, borrowed owners, relocation, owner structs, moves, buffer snapshots and explicit temporary escapes. Add mixed tests with an implicit function or loop arena between explicit scopes.
- Keep a compiler-internal legacy switch during development for differential tests. Disable a placement class independently if its lifetime proof fails. Remove the switch once all gates pass. Publish remaining process-allocation cases explicitly.
- At each public behavior change update the canonical reference, memory cookbook and lesson index, runnable examples, feature checklist, README matrix, internals and changelog. Run `make docs-check`. No parser or editor syntax changes are planned.
