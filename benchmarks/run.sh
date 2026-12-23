#!/bin/sh
set -eu

benchmarks=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
root=$(CDPATH= cd -- "$benchmarks/.." && pwd -P)
compiler="$root/helio"
runs=5

usage() {
    printf 'usage: sh benchmarks/run.sh [--compiler PATH] [--runs COUNT]\n'
}

while [ "$#" -gt 0 ]; do
    case "$1" in
        --help)
            usage
            exit 0
            ;;
        --compiler|--runs)
            if [ "$#" -lt 2 ]; then
                usage >&2
                exit 2
            fi
            case "$1" in
                --compiler) compiler=$2 ;;
                --runs) runs=$2 ;;
            esac
            shift 2
            ;;
        *)
            usage >&2
            exit 2
            ;;
    esac
done

case "$runs" in
    ''|*[!0-9]*) runs=0 ;;
esac
if ! [ "$runs" -gt 0 ] 2>/dev/null; then
    printf '%s\n' '--runs must be a positive integer' >&2
    exit 2
fi

case "$compiler" in
    /*) ;;
    *) compiler="$PWD/$compiler" ;;
esac
if [ ! -f "$compiler" ] || [ ! -x "$compiler" ]; then
    printf 'Compiler is not executable: %s. Run make first or pass --compiler.\n' "$compiler" >&2
    exit 2
fi

export LC_ALL=C
work=$(mktemp -d "${TMPDIR:-/tmp}/helio-bench.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

cc=${CC:-cc}
"$cc" -std=c99 -Wall -Wextra -Werror -pedantic "$benchmarks/timer.c" -o "$work/timer"

check_output() {
    if ! cmp -s "$work/expected" "$work/stdout"; then
        printf '%s produced an unexpected checksum\n' "$name" >&2
        diff "$work/expected" "$work/stdout" >&2 || :
        return 1
    fi
}

median_column() (
    samples=$1
    column=$2
    awk -v n="$runs" -v column="$column" '
        { values[NR] = $column }
        END {
            for (i = 1; i <= NR; i++) {
                for (j = i + 1; j <= NR; j++) {
                    if (values[j] < values[i]) {
                        value = values[i]; values[i] = values[j]; values[j] = value
                    }
                }
            }
            low = values[int((n + 1) / 2)]
            high = values[int(n / 2) + 1]
            printf "%.3f", (low + high) / 2
        }
    ' "$samples"
)

measure() (
    output=$1
    shift
    : > "$work/samples"
    sample=0
    while [ "$sample" -lt "$runs" ]; do
        "$work/timer" "$output" "$@" >> "$work/samples"
        if [ "$output" = "$work/stdout" ]; then
            check_output
        fi
        sample=$((sample + 1))
    done
    wall=$(median_column "$work/samples" 1)
    cpu=$(median_column "$work/samples" 2)
    rss=$(median_column "$work/samples" 3)
    utilization=$(median_column "$work/samples" 4)
    printf '%s %s %s %s' "$wall" "$cpu" "$rss" "$utilization"
)

printf '%s %s | CC=%s | median of %s samples\n' "$(uname -s)" "$(uname -m)" "$cc" "$runs"
printf '%-16s %10s %10s %10s %8s %10s %10s %10s %8s\n' \
    'Workload' 'emit wall' 'emit CPU' 'emit RSS' 'emit CPU%' 'C99 wall' 'C99 CPU' 'C99 RSS' 'C99 CPU%'

benchmark() {
    name=$1
    source="$benchmarks/$name.hlo"
    executable="$work/$name"
    printf '%s\n' "$2" > "$work/expected"

    # Exercise the standalone C link as well as the Helio driver's native build.
    "$compiler" emit-c "$source" > "$work/emitted.c"
    "$cc" -std=c99 -Wall -Wextra -Werror -pedantic -I"$root/runtime" \
        "$work/emitted.c" -o "$work/from-c" -lm
    "$work/from-c" > "$work/stdout"
    check_output

    emit_profile=$(measure /dev/null "$compiler" emit-c "$source")
    c99_profile=$(measure /dev/null "$cc" -std=c99 -Wall -Wextra -Werror -pedantic -I"$root/runtime" \
        "$work/emitted.c" -o "$work/from-c-profile" -lm)
    build_profile=$(measure /dev/null "$compiler" build "$source" -o "$executable")
    "$executable" > "$work/stdout"
    check_output
    run_profile=$(measure "$work/stdout" "$executable")
    set -- $emit_profile
    emit_wall=$1; emit_cpu=$2; emit_rss=$3; emit_utilization=$4
    set -- $c99_profile
    c99_wall=$1; c99_cpu=$2; c99_rss=$3; c99_utilization=$4
    set -- $build_profile
    build_wall=$1
    set -- $run_profile
    run_wall=$1; run_cpu=$2; run_rss=$3; run_utilization=$4
    printf '%-16s %10s %10s %10s %8s %10s %10s %10s %8s\n' "$name" \
        "$emit_wall" "$emit_cpu" "$emit_rss" "$emit_utilization" \
        "$c99_wall" "$c99_cpu" "$c99_rss" "$c99_utilization"
    printf '  end-to-end build: %s ms | native run: %s ms wall, %s ms CPU, %s KiB RSS, %s%% CPU\n' \
        "$build_wall" "$run_wall" "$run_cpu" "$run_rss" "$run_utilization"
}

benchmark fibonacci 3524578
benchmark array_updates 563491624
benchmark mandelbrot 517027
