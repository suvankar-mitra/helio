# 0023 — Compose type parameters through value types

Accepted for the next general-purpose generics slice. Extends
[0022](0022-inferred-generic-functions.md) and
[0004](0004-fixed-arrays-and-specialization.md).

Infer function type parameters recursively through fixed arrays, options,
results, and instantiated value structs. A missing fixed-array length in a
parameter remains an independent specialization dimension. Keep exact type
identity for every concrete component; repeated occurrences of one type
parameter must unify to the same type. Substitute concrete types in copied
function signatures, body annotations, and tagged constructors before
checking each body. Generic scoped handles remain deferred.

Allow value structs with up to eight type parameters and require explicit
type arguments in annotations and constructors. Intern each concrete
instantiation by template and argument tuple, with a 128-instance limit per
struct. Copy fields with recursive type substitution. Reject resource-bearing
type arguments until generic ownership and provenance rules are designed.
Template and partially instantiated types are checker-only: deterministic
C99 emission includes only concrete layouts and function signatures.

Imported modules are parsed after the root source. A qualified generic type
may therefore create a pending instance against an undeclared module type.
Complete its fields, check arity and visibility, and validate type arguments
when the imported declaration is parsed, before semantic checking or C
emission. Preserve the use-site span for diagnostics. Stage 0 and the hosted
frontend share the same type interning and pending-instance logic.
