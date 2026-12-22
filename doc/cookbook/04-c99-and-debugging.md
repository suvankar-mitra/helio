# 04 · C99 and debugging

## Inspect and compile emitted C

Save the output of `emit-c` to inspect lowered calls and runtime helpers.
`emit-c` checks the Helio source before printing C and does not invoke
the native compiler.

```sh
(
    set -eu
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    ./helio emit-c doc/examples/math/named_arguments_in_math.hlo > "$work/math_example.c"
    sed -n '1,50p' "$work/math_example.c"
    "${CC:-cc}" -std=c99 -Wall -Wextra -Werror -pedantic -I runtime \
        "$work/math_example.c" -o "$work/math_example" -lm
    "$work/math_example"
)
```

Normal emitted programs use [helio_rt.h](../../runtime/helio_rt.h). The
[math demo](../examples/math/named_arguments_in_math.hlo) also includes
[helio_math.h](../../runtime/helio_math.h) and calls libm. The hosted compiler
bundle needs the additional C bridge sources and flags supplied by the
internal bootstrap build. Use `tests/bootstrap.sh` to build that bundle.

## Run UBSan and ASan

Use a C compiler with the sanitizer runtimes installed. The bootstrap script and
Helio driver take `CC` as a single executable, so use a wrapper to add flags.
This applies them to the C seed, hosted compiler stages, and native fixtures,
including the standalone C test links.

```sh
(
    set -eu
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    export TMPDIR="$work"
    export HELIO_SANITIZER_CC="${CC:-cc}"
    for sanitizer in undefined address; do
        export HELIO_SANITIZER="$sanitizer"
        cat > "$work/cc-sanitized" <<'WRAPPER'
#!/bin/sh
exec "$HELIO_SANITIZER_CC" "-fsanitize=$HELIO_SANITIZER" \
    -fno-sanitize-recover=all -fno-omit-frame-pointer "$@"
WRAPPER
        chmod +x "$work/cc-sanitized"
        CC="$work/cc-sanitized" sh tests/bootstrap.sh
    done
)
```

On macOS, adding `-g` to the wrapper can make Clang produce a `.dSYM`
bundle beside the temporary executable. Helio's driver cleans up the C
source and executable it expects. The extra bundle makes the suite's
temporary-file check fail.

## Diagnose a parity mismatch

- Read the first failed assertion and its diagnostic. If the suite passes
  on all stages but parity fails, check which comparison failed in
  [tests/bootstrap.sh](../../tests/bootstrap.sh). The script compares
  compiler C first, then test transcripts, then the fixture corpus.
- For a fixture mismatch, build the stages and rerun
  `sh tests/suite.sh` with the path to each stage executable and a separate
  existing artifact directory for each run. Compare the directories with
  `diff -ru`. The suite normalizes its temporary fixture paths before
  saving C and diagnostics. For one runnable file, emit C from each stage
  with the same source path and compare those outputs directly.
- For a compiler C mismatch, reproduce the first two builds and compare
  their C for the same bundle. If Stage 0 and Stage 1 agree, repeat the
  emission from Stage 2 and compare it with Stage 1. The internal
  `--bootstrap-compiler` flag enables compiler-only facilities.

```sh
(
    set -eu
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    make helio_stage0
    cat compiler/*.hlo > "$work/compiler.hlo"
    ./helio_stage0 build "$work/compiler.hlo" -o "$work/stage1" --bootstrap-compiler
    "$work/stage1" build "$work/compiler.hlo" -o "$work/stage2" --bootstrap-compiler
    ./helio_stage0 emit-c "$work/compiler.hlo" --bootstrap-compiler > "$work/stage0.c"
    "$work/stage1" emit-c "$work/compiler.hlo" --bootstrap-compiler > "$work/stage1.c"
    "$work/stage2" emit-c "$work/compiler.hlo" --bootstrap-compiler > "$work/stage2.c"
    diff -u "$work/stage0.c" "$work/stage1.c"
    diff -u "$work/stage1.c" "$work/stage2.c"
)
```

A frontend discrepancy can come from the C seed or from the corresponding
Helio pass in [compiler/](../../compiler/). Both hosted stages also use the
C bridge for AST storage, type layout, ordered lowering, and process I/O.
For a native failure after successful emission, compile the exact C output
with the strict flags above and check whether it reproduces.
