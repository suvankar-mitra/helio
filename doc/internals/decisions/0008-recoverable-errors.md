# ADR 0008: Recoverable errors

**Status:** Accepted

## Context

`option`, `result`, `match`, and postfix propagation are implemented and documented as expected-failure control flow.

## Decision

Represent recoverable failures as typed tagged values, with explicit matching and propagation, rather than stack unwinding exceptions.

## Rationale

The feature checklist and reference state this directly; implementation uses tagged types and checker validation.

## Consequences

Exhaustive match/type rules are compile-time responsibilities. Runtime traps remain for violated runtime safety checks, not normal recoverable outcomes. See [type system](../type-system.md).
