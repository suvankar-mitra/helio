# Standard library and builtin bridge

Helio’s public builtin inventory is maintained in the [builtin reference](../reference/builtins/README.md); `stdlib/math.hlo` is the only current Helio source library module. Its `import math;` handling is special-cased by the compiler and connects to `runtime/helio_math.h`/`libm` for implementation.

Most ordinary builtins are recognized by C-side installation in `stage0/common.c` and lowered by `stage0/codegen.c` to `runtime/helio_rt.h`. This gives the checker exact signatures before code generation while keeping generated programs linked only against their C99 runtime header. Categories include output, arguments and exit status, whole-file and streaming I/O, text inspection/parsing, arena allocation/views and nested relocation, reusable buffers, and numeric math.

When adding a builtin, define its public contract in a dedicated reference page and index it; install and type it in the compiler; lower it; add runtime support if necessary; add direct and negative tests; and update examples/cookbook only when it is helpful for learning. If a builtin is instead appropriate as portable Helio library code, prefer `stdlib/`—but account for module/import and bootstrap consequences.

The project does not claim a package manager or a general module ecosystem. User modules are local relative `.hlo` imports with explicit `pub` exports; see the reference for their contract.
