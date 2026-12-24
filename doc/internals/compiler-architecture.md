# Compiler architecture

## Pipeline

```text
.hlo source
  -> source loading / spans (C)
  -> lexer + parser policy (Helio) -> C-owned AST and type records
  -> checker policy (Helio) + C-owned type/layout helpers
  -> Helio emission helpers + ordered C lowering
  -> C99 translation unit -> cc/clang/gcc -> native executable
```

`stage0/driver.c` owns the source-to-C entry point (`h_compiler_emit`) and native process invocation. It initializes `Program`, asks the frontend to parse imported modules, runs `check`, and calls `generate`. `stage0/helio.h` is the shared internal ABI: it defines `Program`, `Node`, `Type`, `Symbol`, `Function`, spans, and their relationships.

Stage 0 is `helio_stage0`: C support files plus `stage0/seed_parser.c`. Stage 1 (`helio`) is produced by compiling the concatenated `compiler/*.hlo` bundle with Stage 0. Stage 2 recompiles that same bundle with Stage 1. The order of the wildcard bundle is therefore part of the hosted compiler build contract.

## Component boundaries

| Area | Primary source | Boundary / invariant |
| --- | --- | --- |
| Seed frontend | `stage0/seed_parser.c` | Only Stage 0 parses directly in C. |
| Hosted frontend | `compiler/lexer.hlo`, `compiler/parser.hlo` | Makes token and grammar decisions through the bridge. |
| Diagnostics | `compiler/diagnostics.hlo`, `stage0/common.c` | Every frontend failure retains a source span and caret diagnostic. |
| Semantic policy | `compiler/checker.hlo` | Applies language rules; C owns record allocation, interning, and some layouts. |
| C emission | `compiler/codegen_c.hlo`, `stage0/codegen.c` | Hosted helpers spell selected constructs; C walks ordered ASTs and performs aggregate/control-flow lowering. |
| CLI and host services | `compiler/driver.hlo`, `stage0/driver.c` | Helio dispatches commands; C performs filesystem, process, temporary-file, and `cc` work. |

The hosted modules intentionally rely on `compiler_*` bridge functions declared in `stage0/helio_host.h`. They are not a stable user API. Do not change a bridge handle, enum number, or struct layout without updating both C and Helio and proving bootstrap parity.

## Change checklist

A grammar change generally touches lexer, parser, seed parser, references, syntax highlighting, fixtures, and bootstrap. A semantic rule usually touches checker policy and C bridge helpers, then negative diagnostics. A generated representation change also touches C codegen and `runtime/helio_rt.h`. Keep Stage 0 sufficient to build the hosted bundle; it is a seed, not an alternate product compiler.

Known boundary: the project is partially, not fully, self-hosted. C retains storage, parts of code generation, float validation, type/layout operations, import/file/process services, and bootstrap orchestration. See [bootstrap](bootstrap.md).
