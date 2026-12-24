# C99 runtime

`runtime/helio_rt.h` is a header-only C99 runtime included in generated programs and, with a shared-definition mode, compiler binaries. It provides the minimum dynamic facilities Helio code needs: checked arithmetic/indexing, strings, formatting/interpolation, arenas/views, buffers, streams/files, arguments, and status exits. `runtime/helio_math.h` provides the math bridge and constants; generated math programs link `-lm`.

Key representations are `HString` (bytes plus length), `HView` (data, length, element size), `HArena`/chunks, `HByteBuffer`, tagged checked-result structs used by fallible builtins, and `HFileStream`. Runtime failure uses `h_fail` and terminates; compile-time errors must instead be diagnosed by the compiler.

`h_allocate` deliberately retains ordinary text allocations until process exit.
For local text the emitter selects arena-aware helpers with the selected function, iteration or result arena. File reads place both
the terminated path and result in that arena. Line reads grow a temporary
buffer there. Buffer snapshots copy the exact byte length independently of
the buffer owner. The ordinary helpers remain available for escaping results.
The borrowed result destination may be NULL. The text helpers dispatch
to process storage before any arena allocation. `h_result_copy` uses the
byte length and preserves embedded NULs. Empty copies use static storage.
Arenas are unlinked on lexical cleanup or owner destruction. `h_arena_relocate` can promote the
active inner arena into its direct enclosing arena by linking chunk chains
without copying. A consumed arena forwards later buffer growth to the
destination; its record is reclaimed with that destination. `HView` bounds
checks are a runtime defense in addition to checker rules. Buffers are
arena-backed and intentionally not general heap objects.

The runtime is a thin implementation boundary, not an independent standard library specification. Public names, types, and failure behavior are documented in [builtins](../reference/builtins/README.md). Keep it C99, dependency-free apart from the C/POSIX facilities already used by the project, and compatible with `-Wall -Wextra -Werror -pedantic`.
