# Type system implementation

The canonical contracts are the [type reference](../reference/types/README.md). Internally, `Type` in `stage0/helio.h` has a `TypeKind`, unique id, source name, element/failure links, fixed array length, struct fields, declaration state, module owner, and scoped/owned payload flags. `primitive()` initializes `void`, `int`, `float`, `bool`, and `string`; helpers construct arrays, scoped handle types, and tagged `option`/`result` types.

`Field` represents struct fields and function parameters, including a default AST, parameter index, and (for scoped returns) lifetime relation. `Function` has result, parameter list/count, and optional template/specialization relationship. These C records are the authority for identity and layout; hosted checker code compares them through bridge handles and type-name/kind helpers.

Generic type parameters carry optional concrete defaults. A call stores explicit
and inferred type arguments before specialization; the complete tuple is part
of a function instance's identity, including return-only parameters. Scoped
handle arguments are accepted only when no generic result uses their type.
For generic structs, a scoped argument requires every occurrence of its type
parameter to be a direct field associated with an `arena_owner` field. The
concrete instance then follows the ordinary owner struct checks. See
[ADR 0024](decisions/0024-explicit-and-owned-generics.md).

## Arrays and specialization

An ordinary `[T; N]` is a fixed-size value type. A parameter written `[T]` is a length-independent array parameter: the checker accepts compatible fixed arrays and C-side specialization cloning produces a concrete function copy for each required length. This makes C layout concrete while preserving a simple source-level call. Do not add runtime-sized array semantics by assuming this mechanism supplies them; dynamic storage is represented by scoped handles/views instead.

## Tagged and scoped types

`option[T]` and `result[T, E]` lower as tagged C representations. `owned[T]` and `view[T]` are scoped types with different mutability and move rules; `arena` is a capability-like type. Type layout, tags, and generated declarations are emitted by C lowering. Changing a type kind requires coordinated enum/ABI work across `helio.h`, seed and hosted parser/checker, C codegen, runtime if applicable, and tests.

There are no implicit primitive coercions. Keep type rules explicit and reject unsupported composite formatting, equality, or conversions at compile time rather than relying on C behavior.
