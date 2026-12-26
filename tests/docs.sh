#!/bin/sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
reference="$root/doc/reference"
count=0

require_page() {
    page=$1
    if [ ! -s "$reference/$page" ]; then
        printf 'missing canonical reference page: %s\n' "$page" >&2
        exit 1
    fi
    case "$page" in
        *README.md) example_pattern="" ;;
        cli/*) example_pattern='^```sh$' ;;
        *) example_pattern='^```helio$' ;;
    esac
    if [ -n "$example_pattern" ] && ! grep -q "$example_pattern" "$reference/$page"; then
        printf 'missing inline example: %s\n' "$page" >&2
        exit 1
    fi
    count=$((count + 1))
}

for name in val var func struct if else for in break continue return true false arena match \
    import pub owned view option result tag propagation; do
    require_page "keywords/$name.md"
done

for name in int float relocate print println eprint eprintln read-line read-file write-file \
    file-open-read file-open-write file-open-append file-read-line file-write file-close \
    arg-count arg-at exit-code text-byte text-slice parse-int parse-float arena-new arena-destroy alloc slice array-push array-pop array-capacity \
    buffer-new buffer-with-capacity buffer-len buffer-capacity buffer-clear buffer-pop \
    buffer-push buffer-append buffer-string sqrt floor ceil round sin cos pow fabs abs-int \
    min-int max-int clamp-int gcd lcm isqrt clamp-float; do
    require_page "builtins/$name.md"
done

for name in primitive-values arrays structs tagged-types arena-owner scoped-handles; do
    require_page "types/$name.md"
done

for name in programs-and-main bindings-and-mutability scope expressions-and-operators \
    conditionals functions-and-calls string-interpolation recoverable-errors \
    fallible-propagation arenas-and-lifetimes ownership-and-moves views modules math-library; do
    require_page "concepts/$name.md"
done

for name in version build run emit-c bootstrap-check; do
    require_page "cli/$name.md"
done

for index in README.md keywords/README.md builtins/README.md types/README.md \
    concepts/README.md cli/README.md; do
    require_page "$index"
done

printf 'ok - %s canonical reference pages present\n' "$count"

# Each lookup row pairs a chapter section with its canonical reference.
for entry in "$reference"/keywords/*.md "$reference"/builtins/*.md; do
    case "$entry" in */README.md) continue ;; esac
    page=${entry#"$reference"/}
    if ! grep -F "](../reference/$page)" "$root/doc/cookbook/README.md" |
        grep -Eq '^\| .*\]\([0-9][0-9]-[^)]*\.md#[^)]+'; then
        printf 'missing cookbook lesson for %s\n' "$page" >&2
        exit 1
    fi
done
printf 'ok - cookbook indexes cover keywords and builtins\n'

# Check inline repository-relative Markdown targets. External URLs are not
# fetched, and fenced program text is not interpreted as documentation links.
(
    cd "$root"
    find README.md ROADMAP.md CONTRIBUTING.md CHANGELOG.md doc benchmarks editors -name '*.md' -type f -print |
    while IFS= read -r document; do
        awk '
            /^```/ { fenced = !fenced; next }
            !fenced {
                line = $0
                while (match(line, /\]\([^()[:space:]]+\)/)) {
                    target = substr(line, RSTART + 2, RLENGTH - 3)
                    if (target !~ /^[[:alpha:]][[:alnum:]+.-]*:/)
                        print target
                    line = substr(line, RSTART + RLENGTH)
                }
            }
        ' "$document" |
        while IFS= read -r target; do
            path=${target%%#*}
            if [ -n "$path" ]; then
                destination="$(dirname "$document")/$path"
            else
                destination="$document"
            fi
            if [ ! -e "$destination" ]; then
                printf '%s: broken relative link: %s\n' "$document" "$target" >&2
                exit 1
            fi
            if [ "$path" != "$target" ]; then
                anchor=${target#*#}
                # GitHub-style simple heading anchors used by the docs.
                if ! awk -v anchor="$anchor" '
                    /^#+[[:space:]]/ {
                        heading = tolower($0)
                        sub(/^#+[[:space:]]+/, "", heading)
                        gsub(/[^[:alnum:] _-]/, "", heading)
                        gsub(/ /, "-", heading)
                        if (heading == anchor) found = 1
                    }
                    END { exit !found }
                ' "$destination"; then
                    printf '%s: missing heading anchor: %s\n' "$document" "$target" >&2
                    exit 1
                fi
            fi
        done || exit 1
    done
)
printf 'ok - relative Markdown links resolve\n'

for example in "$root"/doc/examples/*/*.hlo; do
    entry=${example#"$root"/}
    case "$entry" in
        doc/examples/modules/math_utils.hlo) entry=doc/examples/modules/main.hlo ;;
        doc/examples/modules/generic_box.hlo) entry=doc/examples/modules/generic_main.hlo ;;
    esac
    if ! awk -v command="./helio run $entry" '
        !/^\/\// { exit }
        /^\/\/ Execute/ && index($0, command) { run = 1 }
        /^\/\/ Behavior: .+/ { behavior = 1 }
        /^\/\/ Expected (output|stdout|stderr)/ { output = 1 }
        END { exit !(run && behavior && output) }
    ' "$example"; then
        printf "Missing run command, behavior or expected output in %s\n" "$example" >&2
        exit 1
    fi
done
printf 'ok - example headers document execution, behavior and output\n'
