# Helio roadmap

Helio `0.2.0` is an experimental, ahead-of-time toy language that transpiles
to C99. The project is useful for learning compiler construction and for small
programs, but it is not a production platform or a stability promise.

## Near term

- Standard input and streaming file I/O.
- Local source modules with explicit public surfaces.
- Reusable mutable buffers and a small growable-array facility.
- Explicit numeric conversions, bitwise operations, and shifts.

## Memory-model work

- Scoped temporary text reclaimed with lexical arenas.
- Transferable arena owners and arena relocation, after defining
  out-of-order-safe teardown.
- No stack-unwinding exceptions: structured `return`, tagged outcomes, and
  deterministic arena cleanup remain the model.

## Bootstrap direction

The long-term goal is to move more of the compiler into `compiler/*.hlo` while
keeping Stage 0 a small, auditable seed. Today the self-hosted passes cover
diagnostics, lexer/parser decisions, type-checking decisions, and parts of C
emission. C remains responsible for AST, span, symbol, and type storage,
ordered C99 traversal, float validation, and process/file services. Bootstrap
parity is continuously checked across Stages 0–2.

For the authoritative implemented-versus-planned feature list, see
[doc/features.md](doc/features.md).
