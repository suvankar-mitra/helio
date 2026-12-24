# Helio roadmap

Helio is a small, experimental native language for learning compiler design
and building command-line programs. This roadmap records ideas, not release
commitments. See the [feature checklist](doc/features.md) for what is already
implemented and the [release notes](CHANGELOG.md) for recent changes.

## Language and standard library direction

The [prioritized feature checklist](doc/features.md#remaining-work-in-priority-order)
owns the implementation order for remaining language and library work. The
immediate focus is numeric utilities, scoped temporary text, and practical
typed collections, followed by more flexible arena ownership, generics,
associative collections, C interoperability, and library expansion.

Preserve the existing structured error model, compile-time safety checks,
and deterministic arena cleanup rather than introducing exceptions or garbage
collection. Nested lexical arena relocation is already implemented; fully
transferable arena owners remain planned work.

## Bootstrap direction

Move more compiler behavior into `compiler/*.hlo` while keeping Stage 0 a
small, auditable seed. See the [compiler architecture](doc/compiler.md) for
the current division between Helio and C.
