# ADR 0006: Semicolons and tail returns

**Status:** Accepted

## Context

Parser tests and the reference require terminators for ordinary statements and allow a block’s final expression to provide a value.

## Decision

Use consistent semicolon requirements while retaining expression-oriented blocks and implicit final-expression function returns.

## Rationale

Commit history explicitly records standardizing terminators. The balance between parse clarity and expression ergonomics is inferred from the resulting grammar.

## Consequences

Grammar changes must preserve exact parser diagnostics and final-expression checking. See [lexer and parser](../lexer-and-parser.md).
