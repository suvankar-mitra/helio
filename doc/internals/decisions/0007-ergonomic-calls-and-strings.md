# ADR 0007: Ergonomic calls and strings

**Status:** Accepted

## Context

Helio supports string interpolation, named call arguments, and typed constant default parameters.

## Decision

Resolve named/default call arguments during checking and lower interpolation through runtime string helpers.

## Rationale

The checker enforces ordering, uniqueness, presence, and types; C99 lacks defaults, so call-site resolution is necessary. This is evidenced by the implementation.

## Consequences

Defaults remain constrained by the parser/checker’s supported constant expressions; interpolation supports only checked printable primitives. See [semantic analysis](../semantic-analysis.md) and [runtime](../runtime.md).
