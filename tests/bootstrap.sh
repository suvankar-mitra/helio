#!/bin/sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/helio-bootstrap.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

cd "$root"
"${CC:-cc}" -std=c99 -Wall -Wextra -Werror -pedantic -O2 -Iruntime \
    -DHELIO_RUNTIME_SHARED "-DHELIO_ROOT=\"$root\"" \
    stage0/common.c stage0/seed_parser.c stage0/checker.c stage0/codegen.c stage0/driver.c \
    -o "$work/helio_stage0"

bundle="$work/compiler.hlo"
cat compiler/diagnostics.hlo compiler/lexer.hlo compiler/parser.hlo \
    compiler/checker.hlo compiler/codegen_c.hlo compiler/driver.hlo > "$bundle"

"$work/helio_stage0" build "$bundle" -o "$work/helio_stage1" --bootstrap-compiler
echo 'Built Stage 1 with Stage 0'
"$work/helio_stage1" build "$bundle" -o "$work/helio_stage2" --bootstrap-compiler
echo 'Built Stage 2 with Stage 1'

for stage in 0 1 2; do
    "$work/helio_stage$stage" emit-c "$bundle" --bootstrap-compiler > "$work/compiler.$stage.c"
    mkdir "$work/corpus.$stage"
    sh tests/suite.sh "$work/helio_stage$stage" "$work/corpus.$stage" > "$work/suite.$stage"
    printf 'Stage %s ' "$stage"
    tail -n 1 "$work/suite.$stage"
done

cmp "$work/compiler.0.c" "$work/compiler.1.c"
cmp "$work/compiler.1.c" "$work/compiler.2.c"
cmp "$work/suite.0" "$work/suite.1"
cmp "$work/suite.1" "$work/suite.2"
diff -r "$work/corpus.0" "$work/corpus.1"
diff -r "$work/corpus.1" "$work/corpus.2"
echo 'PASS: compiler C, fixture C, diagnostics and native behavior agree across Stages 0–2'
echo 'Hosted C retained: AST and span storage, float validation, checker traversal, C99 lowering, and process/file I/O'
