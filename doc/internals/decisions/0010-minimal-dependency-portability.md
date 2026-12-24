# ADR 0010: Minimal dependencies and POSIX portability

**Status:** Accepted

## Context

The README and build use Make, a C99 compiler, shell tools, and a small runtime; CI targets Ubuntu/GCC and macOS/Clang is locally supported.

## Decision

Avoid language-specific package dependencies and target supported POSIX hosts with C99 toolchains.

## Rationale

This follows the checked-in build/runtime design. Wider platform support is not evidenced: native Windows is documented as unsupported.

## Consequences

Keep tooling POSIX shell/C/Helio where practical and avoid adding Python, JavaScript, or TypeScript dependencies. Platform-sensitive host services need CI or documented limitations. See [testing](../testing.md).
