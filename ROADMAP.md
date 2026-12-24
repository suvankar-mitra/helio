# Helio roadmap

Helio is a small, experimental native language for learning compiler design
and building command-line programs. This roadmap records ideas, not release
commitments. See the [feature checklist](doc/features.md) for what is already
implemented and the [release notes](CHANGELOG.md) for recent changes.

## Language and standard library direction

The [prioritized feature checklist](doc/features.md#remaining-work-in-priority-order)
sets the implementation order for remaining language and library work.
Numeric utilities, scoped temporary text, growable typed arrays and transferable
arena owners are complete. General-purpose generics are next.
Extension functions are priority #6, followed by maps and sets, controlled
C interoperability, and standard library expansion.

Preserve the existing structured error model, compile-time safety checks,
and deterministic arena cleanup rather than introducing exceptions or garbage
collection. Lexical relocation and move-only structs carrying an arena with
its associated data are supported.

## Bootstrap direction

Move more compiler behavior into `compiler/*.hlo` while keeping Stage 0 a
small, auditable seed. See the [compiler architecture](doc/compiler.md) for
the current division between Helio and C.
