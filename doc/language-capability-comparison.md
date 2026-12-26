# Language capability comparison

This matrix compares the current Helio development branch with C99, Go, Rust, Zig, and
Odin. It describes built-in language and standard-library capabilities, not
performance, ecosystem size, or production readiness. **Planned** means a
feature is on the [prioritized backlog](features.md#remaining-work-in-priority-order)
but is not implemented; **Partial** means a more restricted facility exists.

| Capability | Helio | C99 | Go | Rust | Zig | Odin |
| --- | --- | --- | --- | --- | --- | --- |
| Native compilation | Yes (via C99) | Yes | Yes | Yes | Yes | Yes |
| Static typing | Yes | Yes | Yes | Yes | Yes | Yes |
| Integer limit constants | Yes (`int.min_value`, `int.max_value`) | Yes (limits macros) | Yes (math constants) | Yes (`i64::MIN`, `i64::MAX`) | Yes (`std.math`) | Yes (`core:math`) |
| Floating-point limit constants | Yes (`float.min_value`, `float.max_value`) | Yes (`float.h`) | Yes (`math` constants) | Yes (`f64::MIN`, `f64::MAX`) | Yes (`std.math`) | Yes (floating-point constants) |
| Local type inference | Yes | No | Yes | Yes | Yes | Yes |
| Named arguments and default parameters | Yes | No | No | No | No | Yes |
| Expression-oriented conditionals | Yes | Ternary operator | No | Yes | Yes | Yes |
| Value structs and fixed arrays | Yes | Yes | Yes | Yes | Yes | Yes |
| Bounds-checked array indexing | Yes | No | Yes | Yes | Yes (safe modes) | Yes (default) |
| Length-independent fixed-array parameters | Yes (specialization) | No (pointer decay) | No (slices instead) | Yes (const generics) | Yes (comptime) | Yes (parametric types) |
| Explicit numeric conversions | Yes (`int`, `float`) | Yes | Yes | Yes | Yes | Yes |
| Integer bitwise operations and shifts | Yes (checked shifts) | Yes | Yes | Yes | Yes | Yes |
| String interpolation / formatting | Yes | Formatting functions | Formatting functions | Formatting macros | Formatting library | Formatting library |
| Tagged optional and result types | Yes | Manual | Error-return convention | Yes | Yes (optionals and error unions) | Yes (optionals and tagged unions) |
| Exhaustive tagged-value matching | Yes | No | No | Yes | Yes | Yes |
| Structured failure propagation | Yes (`?`) | Manual | Manual | Yes (`?`) | Yes (`try`) | Manual or `or_return` |
| Garbage collector-free | Yes | Yes | No | Yes | Yes | Yes |
| Compile-time ownership and move checks | Partial (scoped handles, owners and owner structs) | No | No | Yes | No | No |
| Built-in lexical arenas | Yes | No | No | No | No | No |
| Zero-copy nested lexical arena relocation | Yes | No | No | No | No | No |
| First-class transferable arena owners | [Move-only structs](reference/types/structs.md#move-only-owner-structs) carry an owner and its data, with scoped borrows and automatic cleanup | Manual allocation | No built-in arena owner | No built-in arena owner | No | No |
| Scoped temporary string storage | Arena-local `+` and interpolation, plus [automatic function, iteration and return storage](reference/concepts/string-interpolation.md) | Manual storage | GC-managed | Yes (owned strings) | Manual or allocator-backed | Manual or allocator-backed |
| Runtime-sized typed storage | Yes (local or explicit arena) | Yes | Yes | Yes | Yes | Yes |
| Automatic allocation for growable arrays and byte buffers | [Yes · copyable elements including strings](features.md#phase-5-milestones) | Manual | Yes | Yes | Yes | Yes |
| Growable typed collections | Yes ([arena-backed owned arrays](reference/builtins/array-push.md), push and pop) | Manual | Yes | Yes | Yes (allocators) | Yes |
| General-purpose type generics | Partial ([generic functions](reference/concepts/functions-and-calls.md#generic-functions) with inferred or explicit arguments and defaults; [generic structs](reference/types/structs.md#generic-value-structs) with defaults; owners and associated scoped handles supported; scoped generic returns pending) | No | Yes | Yes | Yes | Yes |
| Tuple destructuring and multiple returns | Partial ([nested primitive assignments and multiple returns](reference/concepts/tuple-assignment.md); text and resource leaves pending) | Manual structs | Yes (multiple returns) | Yes | Yes (tuples) | Yes |
| Extension functions | Partial ([string parsing receiver forms and proposed conversions](features.md#extensions)) | No | Yes (methods) | Yes (methods and extensions) | No | No |
| Standard maps and sets | Planned | No | Maps; sets via maps | Yes | Yes (maps) | Yes (maps) |
| Source modules and public exports | Yes (local files) | Headers and translation units | Yes | Yes | Yes | Yes |
| Standard streams and file I/O | Yes | Yes | Yes | Yes | Yes | Yes |
| Filesystem, time, networking, and serialization APIs | Planned (basic I/O today) | Partial (standard library) | Yes | Partial (standard library) | Partial | Partial |
| Public C ABI interoperability | Planned | Native | Yes (cgo) | Yes (FFI) | Yes | Yes |
| Built-in concurrency / standard thread APIs | No | No (C99) | Yes | Yes | Yes (threads) | Yes (threads) |
| Official package manager | No | No | Yes | Yes | Yes (build system) | No |

C99 here refers to the ISO language and standard library, not POSIX, compiler
extensions, or third-party packages. Go and Rust can use libraries to provide
additional capabilities such as arenas. Helio's ownership checks apply to
arena-backed values, not a general Rust-style borrow checker. See the
[language reference](reference/README.md) for exact Helio semantics and the
[syntax comparison](syntax-comparison.md) for code examples.

