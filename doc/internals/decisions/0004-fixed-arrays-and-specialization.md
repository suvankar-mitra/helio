# ADR 0004: Fixed arrays and parameter specialization

**Status:** Accepted

## Context

Arrays have fixed lengths and the latest array work adds `[T]` parameter specialization.

## Decision

Represent ordinary arrays as fixed-size values and clone concrete functions for length-independent array parameters.

## Rationale

The implementation uses concrete C layouts and C-side specialization internment. This avoids a general runtime array representation; that trade-off is inferred from the code.

## Consequences

Template copies are compiler-internal and output-sensitive. Dynamic arena-backed data remains owned/view handles. See [type system](../type-system.md).
