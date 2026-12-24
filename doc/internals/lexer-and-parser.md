# Lexer and parser

## Hosted frontend

`compiler/lexer.hlo` scans bytes, whitespace/comments, identifiers, numeric and string literals, operators, and interpolation fragments. `compiler/parser.hlo` is a recursive-descent parser with precedence-based expression parsing. It converts its `LexToken` values into calls on the C bridge, which creates the AST records declared in `stage0/helio.h`.

The hosted lexer/parser are used by Stages 1 and 2. `stage0/seed_parser.c` implements the seed equivalent needed to build them. Grammar changes must preserve both paths until the seed can build the changed bundle.

```text
source bytes -> LexToken(kind,start,width) -> parse_* routines
             -> compiler_parse_* / compiler_* constructors -> Node graph
```

Token kinds share an ABI: single-byte punctuation is its ASCII value and multi-byte tokens begin at `END = 256` in `stage0/helio.h`. `lexer.hlo` documents that dependency. Keep names, order, and integer values synchronized with the seed.

## AST and spans

`Node` carries `kind`, `Span`, child/next links, type/annotation, symbol/function links, call arguments, operator, scope-origin metadata, and flags. `Type` describes primitives, arrays, structs, arenas, scoped handles, and tagged values. `Function` holds parameters, result and body; `Symbol` records mutability, identity, scope depth, origin depth, arena provenance, and move state. The records belong to C allocation; hosted code addresses selected records by typed integer handles.

`Span` points to source text and records byte length, line, column, and source. This is why parser and checker errors can consistently render `path:line:column`, the source excerpt, and a caret underline. The parser limits nesting to 256 levels; retain that defensive limit unless all frontend paths and tests are revised.

## Imports and parse order

`stage0/driver.c` loads file-relative `.hlo` imports, rejects invalid, duplicate, ambiguous, and cyclic module relationships, and parses modules before semantic checking. `import math;` is special: it loads `stdlib/math.hlo` from the build-time checkout root and installs its builtin bridge. Public names and qualification rules are language semantics documented in the reference, not in this file.

When adding syntax, update `stage0/seed_parser.c`, hosted lexer/parser, `tests/suite.sh`, the reference, examples when useful, and `editors/vscode-helio`. Preserve source spans at every constructed node; a parse success with a bad later diagnostic is still a regression.
