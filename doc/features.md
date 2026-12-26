# Helio feature checklist

Helio aims to be a small, statically typed language for native command-line
programs and learning how compilers work. A good test of that scope is a
multi-file program that reads input, validates it, processes it in bounded
memory, and reports results or errors.

Checked items are implemented on the development branch. See the
[collection milestones](#phase-5-milestones) and the
[language and library backlog](#remaining-work-in-priority-order) for future work.

## Language core

- [x] Signed 64-bit `int`, double-precision `float`, `bool`, byte `string`, and
  `void`, with explicit types and local type inference.
- [x] Compile-time `int.min_value` and `int.max_value` constants.
- [x] Compile-time finite `float.min_value` and `float.max_value` constants.
- [x] Lexical scopes, immutable `val`, mutable `var`, and shadowing.
- [x] Arithmetic, comparisons, and short-circuit boolean operators. Integer
  arithmetic traps on overflow and division by zero.
- [x] `if` as a statement or expression, condition and range `for` loops,
  `break`, and `continue`.
- [x] Functions with recursion, explicit and final-expression returns, named
  arguments, and constant defaults. Programs start at `main`.
- [x] Value structs and fixed-size arrays with checked indexing and `.len` on
  arrays, plus compile-time-specialized `[T]` function parameters for calls
  with different fixed lengths.
- [x] String concatenation, comparison, and interpolation of primitive values.
- [x] Line comments and multiline block comments.

## Memory and standard library

- [x] Lexical arenas with deterministic teardown and runtime-sized buffers.
- [x] Move-only `owned[T]`, bounds-checked read-only `view[T]`, and compile-time
  checks for moves and arena escapes.
- [x] Caller-provided arena capabilities and explicit `in arena_parameter`
  provenance contracts for arena-backed function returns.
- [x] Reusable `owned[buffer]` byte/text buffers with checked byte pushes,
  arena-local growth, clear-and-reuse, and immutable copied string results.
- [x] Standard input/output/error, command-line arguments, exit status,
  whole-file I/O, and line-oriented streaming files.
- [x] `import math;` with basic integer helpers, floating-point math, and the
  constants `PI` and `E`.
- [x] File-relative user modules with `pub func`/`pub struct` exports and
  qualified access.

## Compiler and tooling

- [x] Native builds through C99 with `build`, `run`, `emit-c`, and `--version`.
- [x] Source-span diagnostics with caret underlines for frontend errors.
- [x] Stage 0 → 1 → 2 bootstrap checks for generated C, diagnostics, and native
  behavior. The hosted compiler still uses C for internal storage, parts of
  C emission, and OS services.
- [x] Runnable examples, a regression suite, and VS Code syntax highlighting.

## Additional implemented features

- [x] **Recoverable errors.** Use `option[T]` and `result[T, E]` with exhaustive
  `match` for fallible operations.
- [x] **Text and parsing.** Byte length, checked byte access and slicing, and
  fallible integer and float parsing through `option[T]` and exhaustive `match`.
- [x] **Fallible early return.** Postfix `?` propagates `none` or a compatible
  `err`; `? else return value` supplies an explicit failure return. This is
  structured control flow, not stack-unwinding exceptions.
- [x] **Standard streams.** `read_line()` reads stdin line by line as
  `option[string]`; `print`/`println` write stdout and `eprint`/`eprintln`
  write stderr.
- [x] **Streaming files.** Open binary files for line-by-line reads or
  incremental writes, then close them explicitly.
- [x] **Nested arena relocation.** `relocate(inner, outer)` promotes an active
  inner lexical arena into its direct enclosing owner without copying;
  existing handles, views, and growable buffers remain valid. The source arena
  is consumed and its teardown responsibility transfers to the destination.
- [x] **Numeric utilities.** Explicit `int`/`float` conversions define
  range and rounding behavior; integer bitwise operations and shifts have
  defined semantics while preserving strict typing and checked arithmetic.
- [x] **Scoped temporary text.** Concatenation and interpolation within a
  lexical `arena` allocate immutable temporary text in that arena. The checker
  tracks its provenance, rejects escapes, and permits an associated return
  only through the owning arena capability.
- [x] **Growable typed arrays.** Arena-backed `owned[T]` supports checked
  indexing, push, pop and capacity queries without general generics. Slices
  retain their original storage across growth. See [array_push](reference/builtins/array-push.md).
- [x] **First-class transferable arena owners.** [Move-only owners](reference/types/arena-owner.md)
  support bindings, assignment, calls, returns, exclusive scoped borrows and
  out-of-order teardown. [Move-only structs](reference/types/structs.md#move-only-owner-structs)
  transfer an owner with its associated arrays, views and buffers. Arrays
  and tagged payloads cannot contain owners or owner structs.

## Automatic memory management

The [memory roadmap](../ROADMAP.md#memory-management) uses phase numbers
independently of the language and library backlog below.

- [x] **Phase 1. Function storage.** Marked functions share one private
  arena per invocation and release it on normal and early exits.
- [x] **Phase 2. Escape analysis.** Local concatenations, interpolations,
  buffer snapshots and input strings can use [automatic storage](reference/concepts/string-interpolation.md#automatic-text-storage).
- [x] **Phase 3. Loop storage.** [Iteration arenas](reference/concepts/string-interpolation.md#iteration-storage)
  reclaim temporary text on fallthrough, false conditions, jumps, returns
  and error propagation. Outer bindings can keep their values longer.
- [x] **Phase 4. Returned text.** The caller supplies storage for
  [ordinary returned strings](reference/concepts/string-interpolation.md#returned-text)
  and strings in copyable structs, fixed arrays, options and results.

Explicit arenas still govern text allocated in them. Uncertain text lifetimes and
retaining stores can use process storage. Reassigning a binding does
not immediately reclaim its previous bytes.

### Phase 5 milestones

[Automatic dynamic collections](internals/automatic-collections-plan.md)
use iteration or function storage for buffers and arrays of copyable elements
including nested strings. Callers provide storage for fresh owned results. Explicit
arenas remain available for shorter lifetimes.

- [x] **5A. Shared placement.** Represent automatic collection origins separately
  from explicit capabilities and share private cleanup scopes with text.
- [x] **5B. Local construction.** Allow an omitted arena for `alloc`,
  `buffer_new` and `buffer_with_capacity` while preserving existing forms.
- [x] **5C. Owner and view lifetimes.** Infer the required scope across
  moves, growth, slices, nested loops and control-flow joins.
- [x] **5D. Fresh owned results.** Supply a non-null caller destination
  for proven fresh arrays and buffers. Preserve explicit `in` contracts.
- [x] **5E. Text elements.** Keep bytes valid across insertion, indexing,
  slicing, growth and removal, including text in nested values.

See [open questions](../ROADMAP.md#open-questions-after-phase-5) for later
ideas about reuse, borrowing, independent lifetimes and generic collections.

## Remaining work in priority order

Work iteratively using the suggested order below. Independent chunks can be
pulled forward when useful. Complexity is an estimate of engineering effort
and risk on a scale of 1 (small) to 5 (cross-cutting ownership or compiler work).
Dependencies are chunk IDs; a dash means no dependency on another pending chunk.
Check off a chunk after its tests and affected documentation are verified.
Compiler and runtime changes also require bootstrap checks.

### Iteration tracker

| Done | Chunk | Scope | Complexity | Depends on |
| --- | --- | --- | --- | --- |
| [x] | T0 | Primitive tuple patterns and multiple returns | 4/5 | — |
| [ ] | T1 | Text leaves in tuple literals and destructuring | 3/5 | — |
| [ ] | T2 | Text return shapes, forwarding and caller storage | 4/5 | T1 |
| [ ] | T3 | Owned resource leaves and move tracking | 5/5 | — |
| [ ] | T4 | Resource cleanup, wildcard disposal and parallel reassignment | 5/5 | T3 |
| [ ] | T5 | Scoped view leaves and escape checks | 5/5 | — |
| [x] | E0 | Built-in string parsing receiver forms | 2/5 | — |
| [ ] | E1 | Concrete receiver calls with explicit arguments | 3/5 | — |
| [ ] | E2 | Parenthesis-free zero argument calls | 2/5 | E1 |
| [ ] | E3 | User-defined declarations and overload resolution | 4/5 | E1 |
| [ ] | E4 | Imports, visibility and name conflicts | 4/5 | E3 |
| [ ] | E5 | Generic receiver extensions | 5/5 | E3 |
| [ ] | E6 | Mutating and consuming receivers, allocation and lifetime checks | 5/5 | E3 |
| [ ] | E7 | Chaining and migration of builtins with compatibility checks | 3/5 | E2, E3, E6 |
| [ ] | S1 | Path manipulation | 2/5 | — |
| [ ] | S2 | Filesystem queries and directory operations | 3/5 | — |
| [ ] | S3 | File metadata and richer file errors | 3/5 | — |
| [ ] | S4 | Time, durations and timestamps | 3/5 | — |
| [ ] | S5 | JSON parsing and serialization | 4/5 | — |
| [ ] | S6 | TCP sockets and basic networking | 4/5 | — |
| [ ] | S7 | Higher-level network protocols | 5/5 | S6 |
| [ ] | M1 | Map key rules, hashing and ownership | 4/5 | — |
| [ ] | M2 | Typed map implementation | 4/5 | M1 |
| [ ] | M3 | Typed sets using the map implementation | 3/5 | M2 |
| [ ] | G1 | Remaining generic constraints and scoped returns/defaults | 5/5 | — |
| [ ] | C1 | Foreign declaration and ABI design | 4/5 | — |
| [ ] | C2 | Checked C bindings and verification | 5/5 | C1 |

Suggested cross-track order for the next iterations is S1, T1, E1, T2,
S2, S4, S3, E2, E3, E4, E6, E5, E7, T3, T4, T5, M1, M2, M3,
S5, S6, S7, G1, C1, C2.
This favors small independent work and useful foundations while scheduling
the harder ownership work later. Reorder as needed when a feature needs a
particular chunk. For S5, evaluate text ownership and collection needs when
choosing the JSON API. For networking, establish socket ownership and error
contracts within S6. G1 is deferred until needed by a later milestone.
Split chunks further if implementation reveals new dependencies.

### Feature milestones

- [ ] **Syntax-only tuple destructuring and multiple returns.** Add nested
  return shapes, declaration and assignment patterns, wildcard targets, and
  parallel assignment literals. These are syntax, not first-class tuple values;
  multi-return calls cannot initialize one binding. See the
  [technical design](internals/tuple-destructuring-plan.md) and
  [current reference](reference/concepts/tuple-assignment.md).
  - [x] **Milestone 1. Primitive tuple syntax and multiple returns.** Nested
    declaration and assignment patterns, wildcards, parallel tuple literals,
    multiple returns, forwarding, and tuple-returning calls work with `int`,
    `float`, or `bool` leaves.
  - [ ] **Remaining leaves.** Add text and resource leaves with their complete
    ownership and lifetime rules.
- [ ] **Extension functions.** Allow functions declared outside a type to
  be called with receiver syntax such as `value.transform()`. Start with
  concrete receiver types and resolve calls at compile time. Define how imports
  and name conflicts interact with module-qualified calls. Include generic
  receivers using the current generic type support where practical. Keep existing
  function forms available until equivalent extensions pass behavior and
  compatibility tests; only then consider retiring single-purpose forms.
- [ ] **Maps and sets.** Add practical typed associative and membership
  collections, preferably implemented in Helio using the current collection
  and generic facilities. Define key equality, hashing, and memory ownership.
- [ ] **General-purpose generics.** Support reusable, type-safe functions
  and value types parameterized by types, building on existing compile-time
  array-length specialization. Define constraints and specialization limits
  while preserving deterministic C99 emission and ownership rules. **Paused
  after the verified current slice:** functions infer up to eight type
  parameters through direct values, fixed arrays, `option`, `result`, and
  generic value structs. Generic structs take explicit type arguments and can
  compose with those forms. Calls may supply explicit type arguments, and
  trailing generic parameters may have concrete defaults. Generic functions
  transfer arena owners and owner structs; generic structs can hold an arena
  owner or a scoped handle associated with a concrete owner field. Generic
  functions can consume scoped handles when their type parameter does not
  appear in the result. Each function or struct supports up to 128 concrete
  specializations. Declared constraints, generic scoped returns, and generic
  scoped parameter defaults remain open. Resume when a later milestone needs
  these rules or after extension functions and maps and sets are complete.
- [ ] **Controlled C interoperability.** Design explicit, checked foreign
  declarations and C ABI bindings, including clear boundaries for operations
  whose memory safety cannot be verified. Keep C99 portability and avoid
  introducing external dependencies into the core compiler or runtime.
- [ ] **Expanded standard library.** Incrementally supplement existing
  math, text, and file I/O with filesystem operations, time, networking, and
  serialization. Prefer Helio implementations where practical, use thin host
  bridges where needed, and preserve structured recoverable errors.

### Extensions
Extensions are ordinary functions associated with a receiver type, providing
receiver-oriented syntax without requiring classes, inheritance, or dynamic
dispatch.

Only the string parsing receiver forms in the first row are currently
implemented; the other spellings are proposed. Existing function calls remain
available throughout the extension rollout. Retire a single-purpose function
only after its extension has matching checked behavior,
including errors, evaluation order, mutability, moves and lifetimes, and the
compatibility transition has been documented.

The first slice is built-in parsing shorthand. General extension declarations,
static member resolution and conflict handling remain open. In particular,
`parse_int` and `parse_float` after a dot currently select the parsing builtin,
so those names should not be used for struct fields or module exports yet.

| Existing function | Proposed receiver syntax |
| --- | --- |
| `parse_int(text)`, `parse_float(text)` | Implemented: `text.parse_int`, `text.parse_float` (also `()`) |
| `text_byte(text, i)`, `text_slice(text, a, b)` | `text.byte(i)`, `text.slice(a, b)` |
| `array_push(xs, value)`, `array_pop(xs)`, `array_capacity(xs)` | `xs.push(value)`, `xs.pop`, `xs.capacity` |
| `slice(xs, a, b)` | `xs.slice(a, b)` |
| `buffer_len`, `buffer_capacity`, `buffer_clear`, `buffer_pop`, `buffer_push`, `buffer_append`, `buffer_string` | `buf.len`, `buf.capacity`, `buf.clear`, `buf.pop`, `buf.push(byte)`, `buf.append(text)`, `buf.string` |
| `int(x)`, `float(x)` | `x.to_int`, `x.to_float` |
| `abs_int`, `isqrt`, `clamp_int`, `clamp_float` | `n.abs`, `n.isqrt`, `n.clamp(low, high)` |
| `sqrt`, `floor`, `ceil`, `round`, `sin`, `cos`, `fabs` | `x.sqrt`, `x.floor`, `x.ceil`, `x.round`, `x.sin`, `x.cos`, `x.abs` |

`pow`, `gcd`, `lcm`, `min_int`, and `max_int` remain ordinary functions for now:
neither operand is an obvious receiver. File operations also remain functions
until file handles have a distinct type; today's handles are plain `int`.
Constructors, process I/O, and arena relocation need separate design decisions.

- [ ] Support built-in and user-defined extensions on applicable types,
      including primitives, strings, arrays, structs, and collections.
- [x] Support both string parsing receiver forms, including parenthesis-free
      calls, with the existing `option[int]` and `option[float]` results.
- [ ] Support extensions with zero or more explicitly declared parameters.
- [ ] Invoke extensions using dot notation:
      - `numbers.len`
      - `numbers.pop`
      - `numbers.push(42)`
      - `numbers.insert(1, 42)`
- [ ] Allow parentheses to be omitted when no explicit arguments are supplied.
      `numbers.pop` and `numbers.pop()` must be semantically equivalent.
      Access without parentheses invokes the extension immediately rather
      than producing a function reference.
- [ ] Support ordinary function capabilities, including typed parameters,
      return values, named arguments, default parameters, recursion, and
      overloading. Extensions must reuse the ordinary function-overload
      resolution rules.
- [ ] Support extensions that inspect, transform, mutate, borrow, or consume
      their receiver. Extensions may return a value or be void and may
      perform side effects.
- [ ] Enforce receiver mutability at compile time. Mutating extensions
      require a mutable receiver; read-only extensions may operate on
      both immutable and mutable receivers.
- [ ] Support ownership-consuming extensions such as `.transfer`, which
      produces an `owned[T]` value and invalidates the source according
      to Helio's ownership and move-tracking rules.
- [ ] Enforce existing ownership, borrowing, lifetime, and escape-analysis
      rules for receivers, arguments, and returned values.
- [ ] Integrate allocating extensions with compiler-managed implicit arenas.
      Explicit arena declarations must not be required for ordinary usage.
- [ ] Support extension chaining, resolving each subsequent extension
      against the preceding expression's result type and evaluating
      the receiver expression exactly once.
- [ ] Reject chaining after void-returning extensions and reject any
      chain that violates mutability, ownership, or lifetime rules.
- [ ] Treat struct members and extensions as sharing the same member-access
      namespace for a receiver type. Reject extensions whose names conflict
      with existing struct members, regardless of parameter signatures,
      declaration order, or module origin.
- [ ] Resolve extensions statically at compile time using the receiver type,
      extension name, and applicable argument signature. Reject ambiguous
      overloads at compile time.
- [ ] Unify existing built-in dot-access operations, such as `.len`, under
      the extension mechanism while preserving their existing behaviour.
- [ ] Lower extensions through the ordinary function infrastructure wherever
      possible, using an implicit receiver parameter or compiler intrinsics
      where necessary. Do not introduce runtime method lookup.
- [ ] Finalize user-defined extension declaration syntax, receiver-effect
      modifiers, visibility, and module-resolution rules.
- [ ] Add positive and negative regression tests, preserve bootstrap parity,
      and update the language reference, Helio Book, examples, editor
      syntax highlighting, and README capability matrix.


Keep the language small: classes, inheritance, concurrency, asynchronous
programming, and metaprogramming are not part of this prioritized backlog.

See the canonical [language reference](reference/README.md),
[cookbook](cookbook/README.md), and [example index](examples/README.md)
for current syntax, behavior, and runnable examples.
