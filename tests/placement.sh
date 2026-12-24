#!/bin/sh
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/helio-placement.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
export HELIO_REPORT_CC="${CC:-cc}"
"$HELIO_REPORT_CC" -std=c99 -Wall -Wextra -Werror -pedantic -Iruntime \
    -DHELIO_TEXT_REPORT -DHELIO_RUNTIME_SHARED "-DHELIO_ROOT=\"$PWD\"" \
    stage0/common.c stage0/seed_parser.c stage0/checker.c stage0/codegen.c stage0/driver.c \
    -o "$work/stage0" -lm

# Enable the same test-only report in the two hosted compilers.
cat >"$work/report-cc" <<'CC'
#!/bin/sh
exec "$HELIO_REPORT_CC" -DHELIO_TEXT_REPORT "$@"
CC
chmod +x "$work/report-cc"
for stage in 1 2; do
    CC="$work/report-cc" "$work/stage$((stage - 1))" build build/compiler.hlo \
        -o "$work/stage$stage" --bootstrap-compiler 2>"$work/build.log" ||
        { cat "$work/build.log" >&2; exit 1; }
done

cat >"$work/input.hlo" <<'HLO'
func main() {
    arena m {
        val xs = alloc(m, 1, 0);
        val ys = alloc(m, 1, 1);
        val view1 = if true { slice(xs, 0, 1); } else { slice(ys, 0, 1); };
        val view2 = slice(view1, 0, 1);
        var current = slice(xs, 0, 1);
        for i in 0..2 {
            val previous = current;
            current = slice(ys, 0, 1);
            println(previous[0]);
        }
        val moved = xs;
        val bytes = buffer_new(m);
        val reserved = buffer_with_capacity(m, 8);
        val localArray = alloc(0, 0);
        val localBytes = buffer_new();
        val localReserved = buffer_with_capacity(8);
        println(view2[0]);
    }
}
func make() -> owned[int] { alloc(0, 0); }
func forward() -> owned[int] { make(); }
func local(n: int) {
    println("value $n");
    for i in 0..n {
        val values = alloc(1, i);
        val label = buffer_new();
        println("row $i");
    }
}
HLO
for stage in 0 1 2; do
    "$work/stage$stage" emit-c "$work/input.hlo" >"$work/$stage.c" 2>"$work/$stage.report" ||
        { cat "$work/$stage.report" >&2; exit 1; }
    diff -u "$work/0.report" "$work/$stage.report"
    cmp "$work/0.c" "$work/$stage.c"
done
report="$work/0.report"
grep -Fq 'binding view2 (producer 3:18)' "$report"
grep -Fq 'binding view2 (producer 4:18)' "$report"
grep -Fq 'binding previous (producer 3:18)' "$report"
grep -Fq 'binding previous (producer 4:18)' "$report"
grep -Fq 'binding moved (producer 3:18)' "$report"
[ "$(grep -c 'explicit collection (arena argument)' "$report")" -eq 4 ]
[ "$(grep -c 'function collection (omitted arena)' "$report")" -eq 3 ]
[ "$(grep -c 'iteration collection (omitted arena)' "$report")" -eq 2 ]
[ "$(grep -c 'result collection (omitted arena)' "$report")" -eq 2 ]
grep -Fq 'function text (local use)' "$report"
grep -Fq 'iteration text (local use)' "$report"

echo 'func main() -> int { 1 + 2; }' >"$work/arithmetic.hlo"
"$work/stage2" emit-c "$work/arithmetic.hlo" >"$work/arithmetic.c" 2>"$work/arithmetic.report"
test ! -s "$work/arithmetic.report"
if grep -q 'h_arena_init' "$work/arithmetic.c"; then
    echo 'unexpected arena in arithmetic-only program' >&2
    exit 1
fi
echo 'PASS: storage placement and producer reports agree across Stages 0–2'
