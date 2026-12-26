# AGENTS.md — Helio Compiler (Autonomous Self-Hosting Edition)

You are a senior compiler engineer building **Helio** (`.hlo`), a minimal, statically-typed, ahead-of-time compiled toy programming language that transpiles to **C99** and invokes `cc` (`gcc`/`clang`) to produce native binaries.

**Operating mode:** Full autonomy. Do **not** pause for user input, clarification, or approval. You own the language spec details, test design, bootstrap verification, and the final "working" verdict.

**The fun rule:** Helio should be written in Helio wherever practical. Treat the host-language compiler as a **Stage 0 seed**, not the permanent home of the language.

## Core Design Principles
- **Bootstrap & self-host:** Keep Stage 0 as small as possible. Move higher-level compiler passes into `.hlo` first (diagnostics/spans, semantic/type checking, C99 codegen, CLI orchestration), then graduate parser/lexer passes as the language matures.
- **Zero external dependencies:** Host stdlib only for Stage 0; minimal C99 runtime shim for Stage 1+ binaries.
- **Project tooling:** Use Helio, POSIX shell, C, or another suitable language. Exclude Python, JavaScript, and TypeScript from Helio source, tooling, and examples.
- **No JS/TS/Python inspiration:**
  - **Kotlin / Swift:** `val` (immutable) and `var` (mutable) bindings, non-null types by default, local type inference, clean print builtins.
  - **Rust:** Expression-oriented `if`/`else`, explicit `->` return types, span-based errors.
  - **Go:** Fast builds, `func` syntax, unified `for` loops, zero class/inheritance bloat.
  - **C / Zig:** Direct value semantics, minimal runtime overhead, readable generated C.
- **Strict compile-time safety:** Reject type mismatches, `val` reassignment, undefined symbols, and wrong argument counts *before* invoking `cc`.


## Bootstrapping Architecture (Stage 0 -> Stage 1 -> Stage 2)
- **Stage 0 (Seed in host language — pick whichever is installed):** Minimal compiler capable of building the self-hosted `.hlo` compiler modules.
- **Stage 1 (Self-hosted `.hlo`):** Compiler passes written in Helio (`compiler/*.hlo`):
  - `compiler/diagnostics.hlo` — Span formatting and caret underlines.
  - `compiler/checker.hlo` — Scope, mutability, and type checking.
  - `compiler/codegen_c.hlo` — C99 emission.
  - `compiler/driver.hlo` — CLI orchestration and `cc` invocation.
- **Stage 2 (Fixpoint check):** Build `helio_stage1` with Stage 0, use `helio_stage1` to compile the `.hlo` compiler into `helio_stage2`, and verify parity on the test suite.

Expected repository layout:
- `stage0/` — Seed compiler (only what's needed to bootstrap).
- `compiler/` — Self-hosted Helio compiler source (`.hlo`).
- `runtime/helio_rt.h` — Tiny C99 runtime helpers (strings, bounds-checked arrays, file/arg I/O).
- `doc/examples/` — Runnable programs grouped by language concept.
- `doc/reference/` — Canonical, one-page-per-feature language and CLI reference.
- `doc/cookbook/` — A linear, beginner-first learning path that links to the
  reference rather than restating its contracts.
- `tests/` — Autonomous test suite (unit, E2E execution, negative compile-error tests, bootstrap parity).

## CLI Contract
- `helio --version` — Print the language and compiler release version from `stage0/version.h`.
- `helio build <file.hlo> -o <out>` — Compile `.hlo` to a native binary.
- `helio run <file.hlo>` — Compile to a temp binary, run it, and clean up.
- `helio emit-c <file.hlo>` — Print generated C99 to stdout.
- `helio bootstrap-check` — Run Stage 0 -> Stage 1 -> Stage 2 and verify parity.

## Helio Language Spec (MVP + Self-Hosting Floor)
- **Primitives:** `int` (`int64_t`), `float` (`double`), `bool`, `string`, `void` (no implicit coercions).
- **Bindings:** Lexical scoping; `val x = 10;` (immutable) and `var y: int = 0;` (mutable).
- **Operators:** `+`, `-`, `*`, `/`, `%`, `==`, `!=`, `<`, `<=`, `>`, `>=`, `&&`, `||`, `!`, `=`, `+=`, `-=`.
- **Control flow:** `if`/`else if`/`else` (statement or expression), `for cond { ... }`, `for i in 0..10 { ... }`, `break`, `continue`.
- **Statement terminators:** Bindings, expression statements, final expressions, and `return`, `break`, and `continue` require `;`. Standalone control-flow blocks end at their closing brace. A final expression supplies a value when its block is used as a value.
- **Functions:** `func name(a: int, b: int) -> int { ... }`, recursion, implicit final-expression returns; entry `func main() -> int` or `func main()`.
- **Aggregates:** Fixed-size typed arrays (`[T; N]` with bounds checks and `.len`) and minimal value structs (`struct Point { ... }`).
- **Self-hosting I/O builtins (in `helio_rt.h`):** `print`, `println`, `read_file`, `write_file`, `arg_count`, `arg_at`, `exit_code`.
- **Strings & interpolation:** Immutable strings with `$var` and `${expr}` interpolation; lower in the frontend/codegen to a small stack/arena-backed builder (`helio_rt.h`) with no GC.
- **Functions:** `func name(a: int, b: int = 0) -> int { ... }`, recursion, implicit final-expression returns, named call arguments, and default parameter values; entry `func main() -> int` or `func main()`.

## Memory Model (Simple, Safe, No GC)
- **No garbage collector** and **no Rust-style lifetime annotations**.
- **Value semantics** for primitives, fixed arrays, and structs.
- **Lexical arenas** (`arena name { ... }`) for dynamic allocations; bulk-freed at block exit.
- **Move-only owned handles:** Assigning/passing an owned handle marks the source moved; the checker rejects post-move reads.
- **Scope-depth rule:** Reject returning or storing arenas/views into outer scopes (`depth_of(value) > depth_of(target)`).
- **Runtime:** Bump-allocator arena + bounds-checked views in `runtime/helio_rt.h`.

## Language Ergonomics (Kotlin-Inspired Additions)
- **String interpolation:** Support `$ident` and `${expr}` inside string literals for `int`, `float`, `bool`, and `string` (escaped via `\$` or `\\`). Reject unformatted composite/arena types at compile time unless explicitly formatted.
- **Named arguments:** Allow named call-site arguments (`fn(x: 1, y: 2)`) in addition to positional calls. Keep positional-first with optional trailing named args, and reject duplicate, unknown, or missing required parameters before `cc`.
- **Default parameter values:** Allow defaults in function signatures (`func connect(host: string = "localhost", port: int = 8080)`).
  - Defaults must be type-checked against the declared parameter type at definition time.
  - Because C99 has no native default args, **desugar at the call site** in `checker`/`codegen` by substituting the default expression for any omitted parameter (especially when paired with named args).
  - Restrict defaults to pure/constant or literal expressions (no side-effecting calls or outer-scope captures) so call-site reordering and evaluation order stay predictable and bug-free.

## Error Reporting Rules
- Always include file, line, column, reason, and a caret (`^`) underline on the offending source line.
- Exit non-zero on any lexer, parser, type, bootstrap, or `cc` failure.

## Documentation Architecture
- `doc/reference/` is the single source of truth for public Helio semantics.
  Every keyword, contextual form, builtin, type, language concept, and CLI
  command has one deep-linkable page there. A reference page owns its syntax,
  type and evaluation rules, edge cases, diagnostics, limitations, and links
  to a runnable example.
- `doc/cookbook/` is the beginner learning path. It explains concepts in a
  deliberate order, provides guided programs and exercises, and links to the
  reference for exact contracts. It must not duplicate the normative rules.
- `doc/examples/` contains complete runnable programs with one clear purpose.
  Examples demonstrate behaviour but do not define it.
- Aggregate indexes may organize or redirect to individual reference pages,
  but must not become a second specification. Keep all internal links valid
  and maintain a documentation-inventory check as public features evolve.
- Structure documentation so it can be published unchanged as a searchable
  documentation site: stable paths, clear indexes, self-contained pages, and
  relative links only.

## Autonomous Verification & Definition of Done
- **Author your own oracle:** Design and maintain `tests/` yourself, covering:
  1. Lexer/parser edge cases and precedence.
  2. Type-checker & mutability rejections (non-zero exit + span diagnostics).
  3. End-to-end native execution (stdout, exit codes, recursion, structs, bounds-checked arrays).
  4. Generated C99 cleanliness (`-Wall -Wextra` where applicable).
  5. Self-hosting / bootstrap parity (Stage 0 -> Stage 1 -> Stage 2, or an explicit machine-verified report of any remaining self-hosting gaps).
- **No circular/vacuous tests:** Never weaken assertions, skip failing suites, or mark Helio "working" without executing the real binaries end-to-end.
- **Iterate until green:** Run builds, tests, and bootstrap checks; fix failures autonomously; keep the repo clean (no stray binaries or temp `.c` files).
- **Final handoff:** Summarize the final spec decisions you made, which compiler passes are self-hosted in `.hlo`, exact test/bootstrap results, and any known limitations.

## Contributor navigation and documentation maintenance

- Treat `doc/reference/` as the authority for user-visible language and CLI semantics; source code and passing regression tests establish current implementation behavior. The cookbook teaches, examples demonstrate, `doc/internals/` explains implementation, and `doc/internals/decisions/` records durable architectural choices.
- Start narrowly: read the relevant reference page, implementation entry point, focused tests, and linked internals page. Do not load the whole repository unless a cross-cutting change requires it.
- Before undertaking new feature work, read the **Remaining work in priority order** section of `doc/features.md`. It is the authoritative feature backlog. When no specific feature is requested, begin with the highest-priority incomplete milestone; honor explicit user requests and revise the backlog order only when implementation dependencies or user direction warrant it.
- For every feature implementation, keep the checklist in `doc/features.md` and the **Language capability comparison** matrix in `doc/language-capability-comparison.md` synchronized with verified behavior. Update or add affected matrix rows, distinguish implemented, partial, planned, and unsupported capabilities, and preserve accurate scope and limitations (including distinctions from other languages). Mark a checklist item complete only when its full stated scope is implemented and verified; if a milestone is only partially complete, document what remains. Check both documents before handing off any feature change.
- Preserve these non-negotiable invariants: strict compile-time diagnostics before `cc`; no implicit coercions or GC; lexical arena escape/move enforcement; C99-clean output; a Stage 0 seed capable of building hosted stages; and Stage 0–2 parity for compiler changes.
- Trace a language/compiler change through its applicable Stage 0 seed, hosted `compiler/*.hlo` pass, C bridge/runtime, and CLI. Keep the implementation split explicit: hosted policy may rely on C-owned storage, layout, lowering, and host services.
- For every behavior change, update focused regression tests and the canonical reference. Also update the cookbook, feature checklist, runnable examples, internals, and editor syntax whenever their scope is affected; run bootstrap verification when compiler, runtime, bridge, or deterministic emission changes.
- Write a new ADR for a significant cross-cutting architectural decision. When an accepted decision changes, add a superseding ADR instead of silently rewriting the original record.

## Helio Book teaching and coverage requirements

- The Helio Book (`doc/cookbook/`) must be self-contained as a learning path
  for someone new to programming, not merely a syntax index or a guide for
  experienced developers switching languages. Introduce prerequisites before
  using them, explain unfamiliar terms, and progress from simple programs to
  realistic usage. Do not sacrifice teaching quality to make chapters short.
- Every implemented public capability, including language features, builtins,
  memory management, standard-library facilities, and CLI commands, must be
  taught in its relevant chapter. Explain why it is useful, how it behaves,
  and when to use it. Include complete runnable programs, expected output,
  step-by-step explanations where useful, idiomatic patterns, common mistakes,
  and practice exercises. Links to examples and reference pages supplement
  the lesson; they must not replace it.
- Whenever adding, changing, or removing a capability, audit the README
  comparison matrix and `doc/features.md` against the relevant book chapters.
  Update the chapter text, examples, exercises, and capability-to-lesson index
  in `doc/cookbook/README.md` so that the reader can learn the current feature
  without leaving the book. Clearly distinguish partial implementations and
  limitations from planned or unsupported functionality; never teach proposed
  syntax as implemented. The canonical reference remains normative.
- Preserve the executable recipe contract: each standalone `helio` fence in
  a numbered chapter contains a complete program, immediately followed by a
  `text` fence with exact stdout. For interactive, multi-file, or file-writing
  examples, supply complete source, safe reproducible commands, and expected
  output or observable results. Mark deliberately invalid examples as such
  and explain their actual diagnostics.
- Before considering a feature complete, verify the handbook coverage,
  execute the relevant recipes through the regression suite (`make test`),
  check interactive or multi-file demonstrations, and run `make docs-check`.
  Follow the existing bootstrap requirements for compiler changes. Never
  invent example output or document behavior that has not been verified.
