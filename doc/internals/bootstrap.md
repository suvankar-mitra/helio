# Bootstrap and self-hosting

`tests/bootstrap.sh` is the bootstrap oracle. It compiles a fresh C seed from `stage0/common.c`, `seed_parser.c`, `checker.c`, `codegen.c`, and `driver.c`; concatenates `compiler/*.hlo`; builds Stage 1 with Stage 0; then builds Stage 2 with Stage 1.

```text
C seed + seed parser -> Stage 0
Stage 0 + compiler bundle -> Stage 1
Stage 1 + same bundle     -> Stage 2
```

For each stage, the script emits C for the compiler bundle and runs the shared regression suite. It requires byte-identical compiler C, equal suite reports, equal fixture C/diagnostic corpus, and equal native behavior. `./helio bootstrap-check` dispatches this through the hosted CLI. Bootstrap files are made in a temporary directory and cleaned by a shell trap.

This is a fixpoint test, not evidence that all compiler operations are Helio. The script reports retained C: AST/span/call-slot/symbol storage, float validation, type layout, ordered C99 traversal, and process/file I/O. Bootstrap deliberately sets `HELIO_BOOTSTRAP_SEED=1`, which omits local-source-module fixtures; the normal Stage 1 `make test` run covers those separately. Preserve this explicit limitation in claims about self-hosting.

Run bootstrap after any compiler, bridge ABI, runtime, bundle-order, or deterministic-codegen change. A byte difference is a compiler regression unless an intentional, reviewed representation change updates all stages consistently.
