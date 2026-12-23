# Helio roadmap

Helio is a small, experimental native language for learning compiler design
and building command-line programs. This roadmap records ideas, not release
commitments. See the [feature checklist](doc/features.md) for what is already
implemented and the [release notes](CHANGELOG.md) for recent changes.

## Near term

- Explicit numeric conversions with defined range and rounding behavior.
- Integer bitwise operations and shifts.
- Explore a small growable typed-array facility, beyond existing byte buffers.

## Memory-model work

- Scoped temporary text reclaimed with lexical arenas.
- Transferable arena owners and arena relocation, after defining
  out-of-order-safe teardown.
- Preserve the existing structured error model and deterministic arena cleanup
  rather than introducing exceptions or garbage collection.

## Bootstrap direction

Move more compiler behavior into `compiler/*.hlo` while keeping Stage 0 a
small, auditable seed. See the [compiler architecture](doc/compiler.md) for
the current division between Helio and C.
