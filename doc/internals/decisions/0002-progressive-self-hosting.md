# ADR 0002: Progressive self-hosting

**Status:** Accepted

## Context

The repository has a C seed parser/compiler and hosted lexer, parser, checker, diagnostics, emission helpers, and CLI dispatch in `compiler/*.hlo`.

## Decision

Keep a minimal Stage 0 seed while moving expressible compiler policy into Helio incrementally.

## Rationale

Git history records hosted lexer/parser and semantic-checking moves. The staged layout demonstrates the project values bootstrapability over an abrupt rewrite; this rationale is partly inferred.

## Consequences

Changes must preserve the seed’s ability to build the hosted bundle. C bridge ABI changes affect both worlds. C still owns storage, selected lowering, and host services. Related: [ADR 0009](0009-bootstrap-parity.md).
