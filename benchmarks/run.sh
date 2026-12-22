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

median() (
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
    sort -n "$work/samples" | awk -v n="$runs" '
        NR == int((n + 1) / 2) { low = $1 }
        NR == int(n / 2) + 1 { printf "%.3f", (low + $1) / 2 }
    '
)

printf '%s %s | CC=%s | median of %s samples (ms)\n' "$(uname -s)" "$(uname -m)" "$cc" "$runs"
printf '%-16s %12s %12s %12s\n' 'Workload' 'Emit C' 'Build + cc' 'Run native'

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

    emit_ms=$(median /dev/null "$compiler" emit-c "$source")
    build_ms=$(median /dev/null "$compiler" build "$source" -o "$executable")
    "$executable" > "$work/stdout"
    check_output
    run_ms=$(median "$work/stdout" "$executable")
    printf '%-16s %12s %12s %12s\n' "$name" "$emit_ms" "$build_ms" "$run_ms"
}

benchmark fibonacci 3524578
benchmark array_updates 563491624
benchmark mandelbrot 517027
