# C99 code generation

`stage0/codegen.c` performs the ordered AST traversal and emits declarations, aggregate layouts, statements, control flow, temporaries, arena cleanup, and call lowering. `compiler/codegen_c.hlo` owns selected policy/spelling helpers: primitive type names, binary/string operators, interpolation formatting/assembly, memory-call spelling, and translation-unit assembly. Generated programs include `helio_rt.h`; math users also include `helio_math.h`.

Examples of deliberate lowering choices:

- `int` arithmetic uses checked `h_add`, `h_sub`, `h_mul`, `h_div`, or `h_mod` where overflow/division diagnostics are needed.
- String `+` and interpolation use `h_concat_in` and `h_interpolate_in` for
  arena destinations. Process storage uses `h_concat` and `h_interpolate`.
  String comparisons use `h_compare`.
- Eligible text results use a leading borrowed `HArena *` in declarations,
  definitions and calls. The emitter copies borrowed text before cleanup
  and forwards destinations for direct returns. The compiler bundle keeps
  its existing bridge signatures. See [result storage](memory-model.md#result-storage).
- Private function and iteration arenas share the cleanup stack with
  explicit arenas. Only marked scopes initialize private storage.
- Arrays and structs are concrete C values; array-parameter templates are emitted after specialization.
- Arena blocks call initialization and deterministic destruction; relocation
  suppresses the consumed source teardown and emits `h_arena_relocate`.
  Views/owned handles lower to runtime view values.
- Owner variables and parameters lower to nullable `HArena *` slots.
  `h_arena_take` clears the source on transfer. The cleanup stack also
  covers owner arguments while later arguments are evaluated. Borrowed
  capabilities participate in text allocation and skip destruction.

The entry wrapper invokes `h_start(argc, argv)`, calls `h_f_main`, and maps an integer result with `h_status`. C output is an implementation artifact, but it is tested under strict C99 warnings. Changes here must preserve deterministic output because bootstrap compares compiler-generated C byte-for-byte across stages. Run `./helio emit-c` for inspection, but test through `make test` and `make bootstrap-check`.

Avoid pushing user language policy into incidental C behavior. Every emitted operation must already have passed semantic checking, and generated C must not depend on non-C99 compiler extensions.
