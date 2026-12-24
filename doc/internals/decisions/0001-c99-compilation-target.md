# ADR 0001: C99 compilation target

**Status:** Accepted

## Context

Helio builds native programs by emitting C and invoking `cc`; the Makefile, driver, runtime, and CI all enforce C99 compilation.

## Decision

Target C99 and use the host C compiler for native binaries.

## Rationale

The implementation evidence shows C99 enables small generated output and a header-based runtime while relying on broadly available toolchains. This rationale is inferred from the implementation and documentation, not a recorded historical debate.

## Consequences

Generated code must remain strict C99 and portable across supported POSIX C toolchains. Some OS/process work remains in C. See [architecture](../compiler-architecture.md) and [code generation](../c99-code-generation.md).
