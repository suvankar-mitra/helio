# Helio compiler internals

This section is for compiler contributors. The [language reference](../reference/README.md) is normative for user-visible semantics; the [cookbook](../cookbook/README.md) teaches those semantics; this directory records how the current implementation realizes them. Historical choices live in the [ADR index](decisions/README.md). See the [feature checklist](../features.md) and [roadmap](../../ROADMAP.md) for delivery priorities.

## Map

- [Architecture](compiler-architecture.md): pipeline, stages, and ownership boundaries.
- [Lexer and parser](lexer-and-parser.md): hosted frontend and C AST bridge.
- [Semantic analysis](semantic-analysis.md) and [type system](type-system.md): checking policy and representations.
- [Memory model](memory-model.md), [C99 code generation](c99-code-generation.md), and [runtime](runtime.md): generated-program implementation.
- [Automatic text implementation](automatic-memory-plan.md) and [Phase 5 collection plan](automatic-collections-plan.md) cover the implementation sequence and test gates.
- [Syntax-only tuple and multiple-return plan](tuple-destructuring-plan.md) records the implemented primitive milestone and remaining leaf types.
- [Standard library](standard-library.md), [bootstrap](bootstrap.md), and [testing](testing.md): public bridges and verification.

When modifying a feature, start at its reference page, then trace its parser, checker, codegen/runtime, tests, and bootstrap effect. Keep this implementation documentation descriptive: a behavior change must first have a deliberate language contract and tests.

## Maintenance convention

Update the language reference for semantic or diagnostic contracts; update the cookbook and runnable examples when users need a learning path; update this directory when component boundaries, invariants, or implementation mechanics change. Update `doc/features.md` for support status, editor syntax for lexical/syntax changes, and tests for every behavioral change. Add an ADR for a durable, cross-cutting architectural decision; supersede, rather than rewrite, an accepted ADR when that decision changes.
