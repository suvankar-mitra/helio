#!/bin/sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
compiler=${1:?path to compiler is required}
artifacts=${2:-}
suite=$(mktemp -d "${TMPDIR:-/tmp}/helio-suite.XXXXXX")
trap 'rm -rf -- "$suite"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

cc=${CC:-cc}
count=0

fail() {
    printf 'FAIL: %s\n' "$*" >&2
    if [ -f "$suite/stderr" ]; then cat "$suite/stderr" >&2; fi
    exit 1
}

pass() {
    count=$((count + 1))
    printf 'ok %02d - %s\n' "$count" "$1"
}

status_is() {
    expected_status=$1
    shift
    observed=0
    "$@" > "$suite/stdout" 2> "$suite/stderr" || observed=$?
    [ "$observed" -eq "$expected_status" ] ||
        fail "$* returned $observed, wanted $expected_status"
}

positive() {
    label=$1
    file=$2
    expected=$3
    exit_status=${4:-0}
    printf '%s' "$expected" > "$suite/expected"

    status_is 0 "$compiler" build "$file" -o "$suite/native output"
    [ ! -s "$suite/stdout" ] && [ ! -s "$suite/stderr" ] || fail "$label build produced output"
    status_is "$exit_status" "$suite/native output"
    cmp -s "$suite/expected" "$suite/stdout" && [ ! -s "$suite/stderr" ] ||
        fail "$label native build output"

    status_is "$exit_status" "$compiler" run "$file"
    cmp -s "$suite/expected" "$suite/stdout" && [ ! -s "$suite/stderr" ] ||
        fail "$label run output"

    status_is 0 "$compiler" emit-c "$file"
    [ ! -s "$suite/stderr" ] || fail "$label emit-c stderr"
    cp "$suite/stdout" "$suite/emitted.c"
    status_is 0 "$cc" -std=c99 -Wall -Wextra -Werror -pedantic -I"$root/runtime" \
        "$suite/emitted.c" -o "$suite/from-c"
    status_is "$exit_status" "$suite/from-c"
    cmp -s "$suite/expected" "$suite/stdout" && [ ! -s "$suite/stderr" ] ||
        fail "$label emitted C output"
    if [ -n "$artifacts" ]; then
        sed "s|$suite/|<fixture>/|g" "$suite/emitted.c" > "$artifacts/$label.raw"
    fi
    pass "$label"
}

negative() {
    label=$1
    source=$2
    location=$3
    message=$4
    excerpt=$5
    underline=$6
    printf '%s\n' "$source" > "$suite/bad.hlo"
    printf '%s:%s: error: %s\n%s\n%s\n' "$suite/bad.hlo" "$location" "$message" "$excerpt" "$underline" > "$suite/expected"
    status_is 1 env CC="$suite/forbidden-cc" "$compiler" build "$suite/bad.hlo" -o "$suite/bad-output"
    [ ! -s "$suite/stdout" ] && cmp -s "$suite/expected" "$suite/stderr" ||
        fail "$label diagnostic differs from oracle"
    [ ! -e "$suite/bad-output" ] && [ ! -e "$suite/cc-invoked" ] ||
        fail "$label reached native compilation"
    if [ -n "$artifacts" ]; then
        sed '1s/^.*\/bad\.hlo:/bad.hlo:/' "$suite/stderr" > "$artifacts/$label.raw"
    fi
    pass "$label"
}

cat > "$suite/forbidden-cc" <<'PROGRAM'
#!/bin/sh
touch "$(dirname "$0")/cc-invoked"
exit 90
PROGRAM
chmod +x "$suite/forbidden-cc"

positive hello "$root/examples/hello.hlo" 'Hello, Helio!
'
positive fib "$root/examples/fib.hlo" '55
'
positive aggregates "$root/examples/arrays_and_structs.hlo" '15
'

cat > "$suite/expression.hlo" <<'PROGRAM'
func twice(x: int) -> int { x * 2 }
func main() -> int {
    // Comments, leading zeroes, scientific notation and operator precedence.
    println(twice(002 + 3 * 4) % 9);
    println(6.25e-1 + 1.25);
    println(!false && 1 < 2 || false);
    println("a" + "b" == "ab");
    println("a\0b" < "a\0c");
    println("say \"hi\" \\");
    println("héllo??!");
    println(-9223372036854775808);
    var x = 1;
    println(x + (x = 3));
    println(false && (x = 20) == 20);
    println(true || (x = 30) == 30);
    println(x);
    { val x = if false { 6 } else if true { 7 } else { 8 }; println(x); }
    println(x);
    37
}
PROGRAM
positive expressions "$suite/expression.hlo" '1
1.875
true
true
true
say "hi" \
héllo??!
-9223372036854775808
4
false
true
3
7
3
' 37

cat > "$suite/control.hlo" <<'PROGRAM'
func choose(x: bool) -> int {
    if x { return 9; } else { 6 }
}
func early(x: bool) -> int {
    if x { return 4; } else { return 5; }
}
func main() {
    var count = 0;
    var limit = 5;
    for i in 0..limit {
        limit = 1;
        if i == 1 { continue; }
        if i == 4 { break; }
        count += i;
    }
    for count > 0 { count -= 1; }
    if !(count == 0) { exit_code(9); }
    if false { println(100); } else if true { println(early(false)); }
    println(choose(true));
    println(choose(false));
}
PROGRAM
positive control "$suite/control.hlo" '5
9
6
'

cat > "$suite/return-paths.hlo" <<'PROGRAM'
func choose(first: bool, second: bool) -> int {
    if first { { return 1; } } else if second { return 2; } else { return 3; };
    println(99);
    "dead tail"
}
func discard(flag: bool) {
    if flag { println(4); 9 } else { println(5); false }
}
func main() {
    println(choose(true, false));
    println(choose(false, true));
    println(choose(false, false));
    discard(true);
    discard(false);
}
PROGRAM
positive return-paths "$suite/return-paths.hlo" '1
2
3
4
5
'

cat > "$suite/block-scopes.hlo" <<'PROGRAM'
func shadow(x: int) {
    { var x = x + 1; x += 1; println(x); }
    { val x = x + 3; println(x); }
    println(x);
}
func main() {
    shadow(4);
    var i = 2;
    for i in i..3 {
        { var i = i; i += 8; println(i); }
        println(i);
    }
    i += 3;
    println(i);
}
PROGRAM
positive block-scopes "$suite/block-scopes.hlo" '6
7
4
10
2
5
'

cat > "$suite/nested.hlo" <<'PROGRAM'
func pack(left: int, right: int) -> int { left * 10 + right }
func main() {
    var x = 2;
    println(pack(x, x = 5));
    var hits = 0;
    for i in 0..4 {
        for if i < 2 { continue; } else { false } {}
        hits += 1;
    }
    println(hits);
}
PROGRAM
positive evaluation-order "$suite/nested.hlo" '25
2
'

cat > "$suite/values.hlo" <<'PROGRAM'
struct Bucket { points: [Point; 2]; }
struct Point { x: int; }
func copy(input: Bucket) -> Bucket { input }
func main() {
    var bucket = Bucket { points: [Point { x: 1 }, Point { x: 2 }] };
    val saved = copy(bucket);
    bucket.points[0].x = 3;
    println(saved.points[0].x);
    println(bucket.points[0].x);
    println(bucket.points.len);
    var grid = [[2, 3], [4, 5]];
    grid[1][0] -= 3;
    println(grid[1][0]);
    println([if true { 9 } else { 4 }][0]);
}
PROGRAM
positive value-semantics "$suite/values.hlo" '1
3
2
1
9
'

cat > "$suite/io.hlo" <<'PROGRAM'
func main() {
    if arg_count() != 2 { exit_code(2); }
    val contents = read_file(arg_at(0));
    write_file(arg_at(1), contents + "\0tail");
    println(contents);
    exit_code(23);
}
PROGRAM
printf 'alpha\000beta' > "$suite/input"
printf 'alpha\000beta\n' > "$suite/expected"
printf 'alpha\000beta\000tail' > "$suite/expected-file"
status_is 0 "$compiler" build "$suite/io.hlo" -o "$suite/io"
status_is 23 "$suite/io" "$suite/input" "$suite/output"
cmp -s "$suite/expected" "$suite/stdout" && cmp -s "$suite/expected-file" "$suite/output" ||
    fail "runtime file and argument I/O"
pass file-and-argument-io

negative wrong-type 'func main() { val x: int = true; }' 1:28 \
    'type mismatch: expected int, got bool' 'func main() { val x: int = true; }' '                           ^^^^'
negative val-reassignment 'func main() { val x = 1; x += 2; }' 1:28 \
    'cannot assign through a val binding' 'func main() { val x = 1; x += 2; }' '                           ^^'
negative val-element 'func main() { val a = [1]; a[0] = 3; }' 1:33 \
    'cannot assign through a val binding' 'func main() { val a = [1]; a[0] = 3; }' '                                ^'
negative undefined 'func main() { println(missing); }' 1:23 \
    "undefined binding 'missing'" 'func main() { println(missing); }' '                      ^^^^^^^'
negative arity 'func main() { println(); }' 1:15 \
    'wrong argument count' 'func main() { println(); }' '              ^^^^^^^'
negative undefined-function 'func main() { missing(); }' 1:15 \
    "undefined function 'missing'" 'func main() { missing(); }' '              ^^^^^^^'
negative excess-argument 'func main() { arg_count(missing); }' 1:15 \
    'wrong argument count' 'func main() { arg_count(missing); }' '              ^^^^^^^^^'
negative wrong-argument-type 'func main() { arg_at(true); }' 1:22 \
    'type mismatch: expected int, got bool' 'func main() { arg_at(true); }' '                     ^^^^'
negative aggregate-print 'func main() { println([1]); }' 1:23 \
    'print expects a primitive value' 'func main() { println([1]); }' '                      ^'
negative nominal-argument-type 'struct A { x: int }
struct B { x: int }
func f(a: A) {}
func main() { f(B { x: 1 }); }' 4:17 \
    'type mismatch: expected A, got B' 'func main() { f(B { x: 1 }); }' '                ^'
negative duplicate-field-initializer 'struct A { x: int }
func main() { val a = A { x: 1, x: missing }; }' 2:33 \
    'duplicate field initializer' 'func main() { val a = A { x: 1, x: missing }; }' '                                ^'
negative duplicate 'func main() { var x = 1; val x = 2; }' 1:30 \
    'duplicate binding' 'func main() { var x = 1; val x = 2; }' '                             ^'
negative mixed-numeric 'func main() { println(2 + 2.5); }' 1:25 \
    'type mismatch: expected int, got float' 'func main() { println(2 + 2.5); }' '                        ^'
negative bad-operator 'func main() { println(true + false); }' 1:28 \
    'arithmetic requires numeric operands' 'func main() { println(true + false); }' '                           ^'
negative bad-index-type 'func main() { println([3][false]); }' 1:27 \
    'type mismatch: expected int, got bool' 'func main() { println([3][false]); }' '                          ^^^^^'
negative bad-condition 'func main() { if 3 { println(1); } }' 1:18 \
    'type mismatch: expected bool, got int' 'func main() { if 3 { println(1); } }' '                 ^'
negative missing-return 'func main() -> int {}' 1:6 \
    'missing return value' 'func main() -> int {}' '     ^^^^'
negative partial-return 'func main() -> int { if true { return 1; } }' 1:6 \
    'missing return value' 'func main() -> int { if true { return 1; } }' '     ^^^^'
negative loop-only-return 'func main() -> int { for true { return 1; } }' 1:6 \
    'missing return value' 'func main() -> int { for true { return 1; } }' '     ^^^^'
negative wrong-return-type 'func main() -> int { return true; }' 1:22 \
    'type mismatch: expected int, got bool' 'func main() -> int { return true; }' '                     ^^^^^^'
negative wrong-tail-type 'func main() -> int { true }' 1:22 \
    'type mismatch: expected int, got bool' 'func main() -> int { true }' '                     ^^^^'
negative bare-nonvoid-return 'func main() -> int { return; }' 1:22 \
    'type mismatch: expected int, got void' 'func main() -> int { return; }' '                     ^^^^^^'
negative unreachable-statement 'func main() { return; println(dead); }' 1:31 \
    "undefined binding 'dead'" 'func main() { return; println(dead); }' '                              ^^^^'
negative unreachable-tail 'func main() -> int { return 1; dead }' 1:32 \
    "undefined binding 'dead'" 'func main() -> int { return 1; dead }' '                               ^^^^'
negative branch-scope 'func main() { if true { val a = 1; } else { println(a); } }' 1:53 \
    "undefined binding 'a'" 'func main() { if true { val a = 1; } else { println(a); } }' '                                                    ^'
negative range-scope 'func main() { for i in 0..1 {} println(i); }' 1:40 \
    "undefined binding 'i'" 'func main() { for i in 0..1 {} println(i); }' '                                       ^'
negative parameter-redeclaration 'func f(x: int) { var x = 2; } func main() {}' 1:22 \
    'duplicate binding' 'func f(x: int) { var x = 2; } func main() {}' '                     ^'
negative range-redeclaration 'func main() { for i in 0..1 { var i = 2; } }' 1:35 \
    'duplicate binding' 'func main() { for i in 0..1 { var i = 2; } }' '                                  ^'
negative parameter-assignment 'func f(x: int) { x = 2; } func main() {}' 1:20 \
    'cannot assign through a val binding' 'func f(x: int) { x = 2; } func main() {}' '                   ^'
negative range-assignment 'func main() { for i in 0..1 { i += 1; } }' 1:33 \
    'cannot assign through a val binding' 'func main() { for i in 0..1 { i += 1; } }' '                                ^^'
negative void-binding 'func main() { var x = println(1); }' 1:19 \
    'binding cannot have type void' 'func main() { var x = println(1); }' '                  ^'
negative continue-outside-loop 'func main() { for false {} continue; }' 1:28 \
    'continue outside a loop' 'func main() { for false {} continue; }' '                           ^^^^^^^^'
negative break-in-own-loop-condition 'func main() { for if true { break; } else { false } {} }' 1:29 \
    'break outside a loop' 'func main() { for if true { break; } else { false } {} }' '                            ^^^^^'
negative invalid-entry-signature 'func main(x: int) {}' 1:6 \
    'main must take no parameters and return int or void' 'func main(x: int) {}' '     ^^^^'
negative recursive-type 'struct A { a: A } func main() {}' 1:8 \
    'recursive value type' 'struct A { a: A } func main() {}' '       ^'
negative lexer 'func main() { @ }' 1:15 \
    'unexpected character' 'func main() { @ }' '              ^'
negative unterminated 'func main() { println("hi); }' 1:23 \
    'unterminated string' 'func main() { println("hi); }' '                      ^'
negative parser 'func main() { val x = 1 val y = 2; }' 1:25 \
    'expected ;' 'func main() { val x = 1 val y = 2; }' '                        ^^^'

negative invalid-escape 'func main() { println("bad\q"); }' 1:27 \
    'invalid string escape' 'func main() { println("bad\q"); }' '                          ^^'
negative missing-exponent 'func main() { println(1e+); }' 1:23 \
    'expected exponent digits' 'func main() { println(1e+); }' '                      ^'
negative integer-too-large 'func main() { println(9223372036854775808); }' 1:23 \
    'integer literal out of range' 'func main() { println(9223372036854775808); }' '                      ^^^^^^^^^^^^^^^^^^^'
negative integer-too-small 'func main() { println(-9223372036854775809); }' 1:24 \
    'integer literal out of range' 'func main() { println(-9223372036854775809); }' '                       ^^^^^^^^^^^^^^^^^^^'
negative lazy-lexing 'func main() { val 3 = 0; @ }' 1:19 \
    'expected identifier' 'func main() { val 3 = 0; @ }' '                  ^'
negative crlf-span "$(printf '// comment\r\nfunc main() {\r\n\t@\r\n}')" 3:2 \
    'unexpected character' "$(printf '\t@')" "$(printf '\t^')"

runtime_failure() {
    label=$1
    source=$2
    location=$3
    message=$4
    underline=$5
    printf '%s\n' "$source" > "$suite/trap.hlo"
    printf '%s:%s: error: %s\n%s\n%s\n' "$suite/trap.hlo" "$location" "$message" "$source" "$underline" > "$suite/expected"
    status_is 1 "$compiler" run "$suite/trap.hlo"
    [ ! -s "$suite/stdout" ] && cmp -s "$suite/expected" "$suite/stderr" ||
        fail "$label diagnostic differs from oracle"
    if [ -n "$artifacts" ]; then
        sed '1s/^.*\/trap\.hlo:/trap.hlo:/' "$suite/stderr" > "$artifacts/$label.raw"
    fi
    pass "$label"
}

runtime_failure upper-bound 'func main() { println([1][1]); }' 1:26 \
    'array index out of bounds' '                         ^'
runtime_failure lower-bound 'func main() { println([1][-1]); }' 1:26 \
    'array index out of bounds' '                         ^'
runtime_failure overflow 'func main() { println(9223372036854775807 + 1); }' 1:43 \
    'integer overflow' '                                          ^'
runtime_failure divide-zero 'func main() { println(1 / 0); }' 1:25 \
    'integer division by zero or overflow' '                        ^'

runtime_failure nested-bound 'func mark() -> int { println(99); 0 } func main() { var a = [[1]]; a[1][mark()] = 3; }' 1:69 \
    'array index out of bounds' '                                                                    ^'

status_is 0 "$compiler" build "$root/examples/hello.hlo" -o "$suite/run-output"
status_is 1 env CC="$suite/missing-cc" "$compiler" build "$root/examples/hello.hlo" -o "$suite/run-output"
case $(cat "$suite/stderr") in
    *'error: C compiler failed (exit 127)'*) ;;
    *) fail "missing native compiler diagnostic" ;;
esac
cat > "$suite/partial-cc" <<'PROGRAM'
#!/bin/sh
while [ "$1" != "-o" ]; do shift; done
printf 'broken native output\n' > "$2"
exit 4
PROGRAM
chmod +x "$suite/partial-cc"
status_is 1 env CC="$suite/partial-cc" "$compiler" build "$root/examples/hello.hlo" -o "$suite/run-output"
[ -z "$(find "$suite" -name 'helio.*' -print)" ] || fail "failed build leaked generated files"
status_is 0 "$suite/run-output"
[ "$(cat "$suite/stdout")" = 'Hello, Helio!' ] || fail "failed build replaced an existing output"
pass native-compiler-failure

mkdir "$suite/private-tmp"
status_is 0 env TMPDIR="$suite/private-tmp" "$compiler" run "$root/examples/hello.hlo"
[ -z "$(find "$suite/private-tmp" -name "helio.*" -print)" ] || fail "temporary directory leaked after run"
status_is 1 env TMPDIR="$suite/private-tmp" CC="$suite/missing-cc" \
    "$compiler" run "$root/examples/hello.hlo"
[ -z "$(find "$suite/private-tmp" -name "helio.*" -print)" ] || fail "temporary directory leaked after cc failure"
pass temp-cleanup

version=$(sed -n 's/^#define HELIO_VERSION "\([^"]*\)"$/\1/p' "$root/stage0/version.h")
printf '%s\n' "$version" | grep -Eq '^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(-dev)?$' ||
    fail "expected a major.minor.patch version with optional -dev in stage0/version.h"
printf 'helio %s\n' "$version" > "$suite/expected"
status_is 0 env CC="$suite/missing-cc" "$compiler" --version
cmp -s "$suite/expected" "$suite/stdout" && [ ! -s "$suite/stderr" ] ||
    fail "compiler version output differs from the release version"
status_is 2 "$compiler" --version extra
[ ! -s "$suite/stdout" ] && grep -q 'helio --version' "$suite/stderr" ||
    fail "expected usage for extra arguments to --version"
pass version

printf 'PASS: %d cases\n' "$count"
