# ADR 0006: Zero-copy inner-arena relocation

**Status:** Accepted

## Context

ADR 0005 limited arena ownership to a lexical block. Some staged workloads,
such as parse-then-keep compilation data, need to retain successful scratch
allocations without copying each allocation.

## Decision

Add `relocate(source, destination)`. It consumes an active inner lexical arena
and transfers its chunk chain and teardown responsibility to its immediately
enclosing arena. The checker re-homes scoped provenance and rejects later use
of the consumed source capability.

## Consequences

Addresses remain stable, cleanup remains deterministic and stack ordered, and
borrowed `arena` parameters remain non-owning. General first-class arena owners
and arbitrary/non-nested relocation remain intentionally out of scope.
