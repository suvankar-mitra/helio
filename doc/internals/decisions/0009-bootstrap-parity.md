# ADR 0009: Bootstrap parity

**Status:** Accepted

## Context

The bootstrap script builds three stages and compares emitted compiler C, fixture artifacts, diagnostics, and native behavior.

## Decision

Use Stage 0 -> Stage 1 -> Stage 2 parity as a required compiler correctness invariant.

## Rationale

This is executable repository policy in `tests/bootstrap.sh`, not merely an aspiration.

## Consequences

Deterministic code generation is required. Compiler-affecting work must run bootstrap verification and must not conceal stage differences by weakening comparisons. See [bootstrap](../bootstrap.md).
