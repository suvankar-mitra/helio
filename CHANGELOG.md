# Release notes

Helio is pre-1.0. Breaking language and compiler changes may occur between
releases. The version reported by the compiler comes from
[stage0/version.h](stage0/version.h); the Git tag identifies the exact release
snapshot.

## Unreleased (after v0.2.0)

- String parsing accepts `text.parse_int` and `text.parse_float`, with or
  without empty parentheses. The original function calls remain available.
- Automatic arrays preserve strings inside structs, fixed arrays, options and results across writes, reads and removal.
- Helpers can return fresh `owned[T]` arrays and
  `owned[buffer]` values. Callers supply storage automatically.
- Local byte buffers and arrays of copyable elements can
  omit their arena argument. Temporary collections are reclaimed after
  each loop iteration. Saved owners and slices keep their backing storage
  in the enclosing iteration or function.
- Callers automatically supply storage for ordinary string results and
  strings inside copyable structs, arrays, options and results.
- Escape analysis reclaims local concatenations, interpolations, buffer
  snapshots and input strings on function exit. Explicit arenas keep their
  existing lifetime rules. Loop-local messages and input lines are reclaimed
  at the end of each iteration, including early exits.
- Standard streams and line-oriented streaming file I/O.
- File-relative source modules with explicit public declarations.
- Arena-backed reusable mutable byte/text buffers.
- Linux portability fix for `realpath` declarations.
- Compilation resource profiling in the benchmark runner.
- Canonical language reference, expanded examples, and project documentation.

## v0.2.0

- Helio-hosted lexer, parser, and semantic checks, with Stage 1 built by default.
- String interpolation, named arguments, and default parameter values.
- Lexical arenas, move-only ownership, read-only views, and arena-associated
  function returns.
- Math library, tagged options and results, fallible propagation, and text
  inspection and parsing.
- Consistent statement terminators, multiline comments, documentation,
  and improved VS Code support.

## v0.1.0

- Initial C99 seed compiler, core language, native build/run/emit commands,
  examples, tests, and bootstrap tooling.

## Versioning policy

Development versions use the `-dev` suffix and releases use
`MAJOR.MINOR.PATCH`. During the pre-1.0 series, bump the minor version for
language or CLI changes and the patch version for compatible fixes. The
[VS Code extension](editors/vscode-helio/README.md) has its own version.
