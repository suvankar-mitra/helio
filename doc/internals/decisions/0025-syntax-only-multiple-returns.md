# ADR 0025: Syntax-only multiple returns

**Status:** Accepted for primitive leaves

## Context

Parallel tuple literals and nested assignment patterns already exist as
syntax, without a tuple value type. Functions need to return matching shapes
without making tuples storable or passable as ordinary arguments.

## Decision

Represent a function's result shape with a private `T_TUPLE` descriptor whose
children are ordered types. This descriptor is valid only in signatures and
direct tuple-returning calls. The checker permits such a call only as the
whole RHS of a destructuring statement or as a matching explicit return.
For now every leaf is `int`, `float`, or `bool`.

Emit a C99 struct type identified by the complete nested shape and leaf
types. Flatten leaves in depth-first order into fields. Functions with an
identical shape share the C type, which makes direct forwarding type-correct.
Snapshot literal expressions and call results before writing targets, so
evaluation is once, left to right, and assignment remains parallel. The seed
and hosted parsers and checkers enforce the same syntax and shape rules.

## Consequences

A tuple result has no Helio binding, parameter, field, or array element type.
Explicit returns are required for multi-return functions. Text and resource
leaves require additional lifetime and cleanup rules before they can use this
lowering. See the [public contract](../../reference/concepts/tuple-assignment.md).
