# ADR 0003: Static typing and immutable-by-default bindings

**Status:** Accepted

## Context

The checker rejects mismatches before C invocation; the language exposes `val` and `var` with lexical scope.

## Decision

Use static types, local inference where unambiguous, immutable `val` bindings, and explicit mutable `var` bindings.

## Rationale

This is directly specified in the reference and implemented by checker symbol/mutability tracking. The design notes favor predictable value semantics; no separate historical alternatives are evidenced.

## Consequences

No implicit coercions or mutable-by-default escape hatch. Diagnostics and checker tests are part of every type-rule change. See [semantic analysis](../semantic-analysis.md).
