# 0022 — Infer and specialize generic functions

Accepted for the first general-purpose generics slice. Extends
[0004](0004-fixed-arrays-and-specialization.md).

Function declarations may introduce up to eight type parameters. A parameter
must occur directly in a required value parameter, so calls can infer it
without explicit type arguments. Repeated occurrences must agree exactly.
This first slice accepts copyable value types only; nested generic types,
generic value declarations, and ownership-aware type parameters are deferred.

The parser keeps each type parameter local to its function. The checker binds
type parameters from call arguments and interns a concrete function per
signature, reusing the existing array-length specialization path. It checks
each copied body under the concrete types, so operations in an unconstrained
generic body are accepted only for specializations where they are valid.
The current limit is 128 specializations per function, including recursive
instantiations. C99 emission sees only concrete signatures and emits them in
deterministic discovery order.

The Stage 0 seed and the hosted parser/checker follow the same inference
rules. The host bridge owns type and AST storage and concrete body cloning;
the hosted checker controls call checking and body semantics. Both compiler
paths must pass bootstrap parity before broadening the type forms.
