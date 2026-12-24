# ADR 0005: Lexical arenas and scoped handles

**Status:** Accepted

## Context

Helio provides lexical arenas, `owned[T]`, and `view[T]`; checker and runtime enforce provenance, moves, and bounds.

## Decision

Use deterministic arena cleanup with move-only owners and read-only views instead of garbage collection.

## Rationale

This is explicit in the language materials and runtime design. The choice offers bounded, visible lifetime management without a collector; alternatives are not documented in repository evidence.

## Consequences

Arena values cannot escape or relocate, ownership moves are checked, and callers supply arena capabilities for cross-function allocation. No named unsafe domains currently exist. See [memory model](../memory-model.md).
