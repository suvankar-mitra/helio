#!/bin/sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
examples="$root/doc/examples"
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
        "$suite/emitted.c" -o "$suite/from-c" -lm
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

positive hello "$examples/basics/hello_world.hlo" 'Hello, Helio!
'
positive tuple-assignment "$examples/basics/tuple_assignment.hlo" '1
2
3
4
2
1
true
5
'
positive multiple-returns "$examples/functions/multiple_returns.hlo" '4
5
true
3.5
0
1
false
3.5
1
true
'
source='func pair() -> (int, bool) { return (1, true); } func main() { val x = pair(); }'
negative tuple-call-scalar "$source" 1:72 'multiple return call requires destructuring or return' "$source" '                                                                       ^^^^'
source='func pair() -> (int, bool) { return (1, true); } func main() { val (a, (b, c)) = pair(); }'
negative tuple-call-shape "$source" 1:72 'tuple shape mismatch' "$source" '                                                                       ^'
source='func pair() -> (int, bool) { return (1, true); } func main() { println(pair()); }'
negative tuple-call-argument "$source" 1:72 'multiple return call requires destructuring or return' "$source" '                                                                       ^^^^'
source='func pair() -> (int, bool) { return (1, true); } func main() { pair(); }'
negative tuple-call-statement "$source" 1:64 'multiple return call requires destructuring or return' "$source" '                                                               ^^^^'
source='func bad() -> (int, bool) { return (1, 2); } func main() {}'
negative tuple-return-leaf "$source" 1:40 'type mismatch: expected bool, got int' "$source" '                                       ^'
source='func bad() -> int { return (1, 2); } func main() {}'
negative tuple-return-in-scalar "$source" 1:28 'tuple return requires a multiple return signature' "$source" '                           ^'
source='func bad() -> (int, string) { return (1, "text"); } func main() {}'
negative tuple-return-text-pending "$source" 1:21 'multiple return leaves must be int, float, or bool' "$source" '                    ^^^^^^'
source='func bad() -> (int, bool) { println(1); } func main() {}'
negative tuple-missing-return "$source" 1:6 'missing return value' "$source" '     ^^^'
source='func pair() -> (int, bool) { return (1, true); } func bad() -> (bool, int) { return pair(); } func main() {}'
negative tuple-forward-shape "$source" 1:85 'tuple return shape mismatch: expected (bool, int), got (int, bool)' "$source" '                                                                                    ^^^^'
source='func main() { val (a, b) = (1, (2, 3)); }'
negative tuple-shape "$source" 1:23 'tuple shape mismatch' "$source" '                      ^'
source='func main() { val (a, a) = (1, 2); }'
negative tuple-duplicate "$source" 1:23 'duplicate binding' "$source" '                      ^'
source='func main() { val (a, b) = (1, 2); (a, b) = (2, 1); }'
negative tuple-immutable "$source" 1:37 'cannot assign to val binding' "$source" '                                    ^'
source='func main() { var (a, b) = (1, true); (a, b) = (2, 3); }'
negative tuple-leaf-type "$source" 1:52 'type mismatch: expected bool, got int' "$source" '                                                   ^'
source='func main() { val (a, b) = (1, "hi"); }'
negative tuple-text-pending "$source" 1:32 'tuple assignment currently requires int, float, or bool leaves' "$source" '                               ^^^^'
positive fib "$examples/functions/recursive_fibonacci.hlo" '55
'
positive generic-functions "$examples/functions/generic_identity.hlo" '42
hello
true
7
2
3
'
positive generic-nested-types "$examples/functions/generic_nested_types.hlo" '4
yes
9
6
true
8
z
'
positive generic-value-structs "$examples/aggregates/generic_value_structs.hlo" '12
blue
3
5
7
red
2
'
positive generic-explicit-defaults "$examples/functions/generic_explicit_defaults.hlo" '7
9
12
7
7
blue
'
positive generic-owner "$examples/functions/generic_owner.hlo" '42
2
1
'
negative generic-repeated-type 'func same[T](a: T, b: T) -> T { a; }
func main() { same(1, "x"); }' 2:23 \
    'type mismatch: expected T, got string' 'func main() { same(1, "x"); }' '                      ^^^'
negative generic-explicit-mismatch 'func first[T](value: T) -> T { value; }
func main() { println(first[string](1)); }' 2:37 \
    'type mismatch: expected T, got int' 'func main() { println(first[string](1)); }' \
    '                                    ^'
negative generic-uninferred 'func seven[T]() -> T { 7; }
func main() { println(seven()); }' 2:23 \
    "cannot infer type argument 'T'" 'func main() { println(seven()); }' \
    '                      ^^^^^'
negative generic-return-only-specialization 'func one[T]() -> T { 1; }
func main() { println(one[int]()); println(one[float]()); }' 1:22 \
    'type mismatch: expected float, got int' 'func one[T]() -> T { 1; }' \
    '                     ^'
negative generic-function-arity 'func first[T](value: T) -> T { value; }
func main() { first[int, string](1); }' 2:15 \
    'wrong number of function type arguments: expected at most 1, got 2' \
    'func main() { first[int, string](1); }' '              ^^^^^'
negative generic-owner-reuse 'func identity[T](value: T) -> T { value; }
func main() { val owner = arena_new(); val moved = identity(owner); arena_destroy(owner); }' 2:83 \
    "use of moved arena owner 'owner'" \
    'func main() { val owner = arena_new(); val moved = identity(owner); arena_destroy(owner); }' \
    '                                                                                  ^^^^^'
negative generic-scoped-reuse 'func length[T](value: T) -> int { value.len; }
func main() { arena scratch { val xs = alloc(scratch, 1, 0); println(length(xs)); println(xs.len); } }' 2:91 \
    "use of moved owned handle 'xs'" \
    'func main() { arena scratch { val xs = alloc(scratch, 1, 0); println(length(xs)); println(xs.len); } }' \
    '                                                                                          ^^'
negative generic-owned-argument 'func identity[T](value: T) -> T { value; }
func main() { arena scratch { val xs = alloc(scratch, 1, 0); identity(xs); } }' 2:62 \
    'generic type argument cannot escape its arena' \
    'func main() { arena scratch { val xs = alloc(scratch, 1, 0); identity(xs); } }' \
    '                                                             ^^^^^^^^'
negative generic-nested-mismatch 'func both[T](a: option[T], b: option[T]) -> bool { true; }
func main() { both(tag option[int].some(1), tag option[string].some("x")); }' 2:64 \
    'type mismatch: expected option[T], got option[string]' \
    'func main() { both(tag option[int].some(1), tag option[string].some("x")); }' \
    '                                                               ^^^^'
negative generic-struct-arity 'struct Box[T] { value: T; }
func main() { val box = Box[int, string] { value: 1 }; }' 2:25 \
    'wrong number of type arguments: expected 1, got 2' \
    'func main() { val box = Box[int, string] { value: 1 }; }' \
    '                        ^^^'
negative generic-struct-owned 'struct Box[T] { value: T; }
func main() { val x: Box[owned[int]] = 0; }' 2:22 \
    'generic struct type argument must be an unscoped value type or associated handle' \
    'func main() { val x: Box[owned[int]] = 0; }' \
    '                     ^^^'
positive aggregates "$examples/aggregates/array_of_structs.hlo" '15
'
positive length-independent-arrays "$examples/aggregates/length_independent_parameters.hlo" '6
150
'
positive float-limits "$examples/basics/float_limits.hlo" 'true
true
'
positive integer-limits "$examples/basics/integer_limits.hlo" '-9223372036854775808
9223372036854775807
'
positive primitive-values-and-scopes "$examples/basics/primitive_values_and_scopes.hlo" 'inner count: 1
3 items at rate 12
true
false
'
positive operators-and-short-circuiting "$examples/basics/operators_and_short_circuiting.hlo" 'total: 17, quotient: 3, remainder: 2
float arithmetic: -0.5
comparisons: true, true, true, true
equality: true, true, true
false
true
right operand evaluated
true
'
cat > "$suite/numeric-utilities.hlo" <<'PROGRAM'
func main() {
    val whole = int(3.9);
    val decimal = float(whole);
    println("$whole / $decimal");
    println(~0);
    println((5 & 3) | (8 ^ 1));
    println(1 << 4);
    println(-16 >> 2);
    println(1 + 2 << 3 == 24);
}
PROGRAM
positive numeric-utilities "$suite/numeric-utilities.hlo" '3 / 3
-1
9
16
-4
true
'
negative bitwise-float 'func main() { println(1.0 & 1.0); }' 1:27 \
    'bitwise operators require int operands' 'func main() { println(1.0 & 1.0); }' '                          ^'
negative integer-conversion-argument 'func main() { println(int(1)); }' 1:27 \
    'type mismatch: expected float, got int' 'func main() { println(int(1)); }' '                          ^'
cat > "$suite/invalid-shift.hlo" <<'PROGRAM'
func main() { println(1 << 64); }
PROGRAM
status_is 0 "$compiler" build "$suite/invalid-shift.hlo" -o "$suite/invalid-shift"
status_is 1 "$suite/invalid-shift"
grep -F 'integer overflow or invalid shift count' "$suite/stderr" >/dev/null || fail 'invalid shift trap'
pass invalid-shift-trap
cat > "$suite/invalid-conversion.hlo" <<'PROGRAM'
func main() { println(int(9223372036854775808.0)); }
PROGRAM
status_is 0 "$compiler" build "$suite/invalid-conversion.hlo" -o "$suite/invalid-conversion"
status_is 1 "$suite/invalid-conversion"
grep -F 'numeric conversion out of range' "$suite/stderr" >/dev/null || fail 'invalid conversion trap'
pass invalid-conversion-trap
positive line-and-block-comments "$examples/basics/line_and_block_comments.hlo" '4
// and /* */ are ordinary text inside a string
'
positive string-operations-and-interpolation "$examples/basics/string_operations_and_interpolation.hlo" 'Order: notebook
3 copies of "notebook" at $2.5 each. In stock: true
$item is literal here; \ is one backslash.
byte order: true, equal: true
embedded NUL is part of the string: true
'"$(printf 'one\ttwo\nthree\r')
"
positive text-inspection-and-parsing "$examples/basics/text_inspection_and_parsing.hlo" 'bytes: 3
middle byte: 0
tail bytes: 2
invalid slice
int: -42
not an int
float: 125
not a float
'
positive parsing-extensions "$examples/basics/parsing_extensions.hlo" '12
134
0.45000000000000001
287.89999999999998
invalid
12
once
7
'
positive if-statements-and-expressions "$examples/control-flow/if_statements_and_expressions.hlo" 'cool
bring a jacket
nonzero reading
'
positive conditional-expression-evaluation "$examples/control-flow/conditional_expression_evaluation.hlo" 'first
second
selected second
20
0
7
'
positive condition-loops-and-loop-control "$examples/control-flow/condition_loops_and_loop_control.hlo" '1
3
5
stopped at 7
'
positive half-open-range-loops "$examples/control-flow/half_open_range_loops.hlo" '2
3
4
done
'
positive explicit-and-final-expression-returns "$examples/functions/explicit_and_final_expression_returns.hlo" '6
'
positive named-and-default-arguments "$examples/functions/named_and_default_arguments.hlo" 'world (3)
Helio (2)
recipe (5)
evaluated tea
evaluated cake
cake and tea
2
'
positive fixed-arrays-and-value-copies "$examples/aggregates/fixed_arrays_and_value_copies.hlo" 'before: 4, after: 9, length: 3
10
'
positive struct-fields-and-value-copies "$examples/aggregates/struct_fields_and_value_copies.hlo" 'before: (1, 2)
after: (6, 2)
'
positive lexical-and-owned-arenas "$examples/memory/lexical-and-owned-arenas.hlo" 'Day 1: 12
Day 2: 30
'
positive arena-owner-struct "$examples/memory/arena-owner-struct.hlo" '42
7
3
'
cat > "$suite/owner-struct-exits.hlo" <<'PROGRAM'
struct Batch { values: owned[int] in store, store: arena_owner, label: owned[buffer] in store }
func fill(m: arena, n: int) -> owned[int] in m { alloc(m, 2, n); }
func make(n: int) -> Batch {
    val pool = arena_new();
    arena m in pool {
        var name = buffer_new(m);
        buffer_append(name, "batch");
        return Batch { store: pool, values: fill(m, n), label: name };
    }
}
func consume(b: Batch, n: int) -> int { b.values[0] + n; }
func early() -> int {
    consume(make(0), tag option[int].none()? else return 17);
}
func main() {
    var current = make(3);
    val later = make(4);
    current = make(5);
    println(buffer_string(later.label));
    println(later.values[1]);
    val moved = if true { current; } else { make(6); };
    println(consume(moved, 4));
    println(early());
    make(7);
}
PROGRAM
positive owner-struct-exits "$suite/owner-struct-exits.hlo" 'batch
4
9
17
'
# Check before atexit can hide a missed scope teardown.
sed '/^    h_f_main();/a\
    if (h_arenas) return 125;
' "$suite/emitted.c" > "$suite/check-owner-cleanup.c"
grep -q "if (h_arenas) return 125;" "$suite/check-owner-cleanup.c" || fail "missing owner cleanup assertion"
status_is 0 "$cc" -std=c99 -Wall -Wextra -Werror -pedantic -I"$root/runtime" \
    "$suite/check-owner-cleanup.c" -o "$suite/check-owner-cleanup" -lm
status_is 0 "$suite/check-owner-cleanup"
pass owner-struct-cleanup
positive function-text "$examples/memory/function-text.hlo" 'Processing 7
Finished 7
'
[ "$(grep -c 'h_arena_init()' "$suite/emitted.c")" -eq 1 ] &&
    [ "$(grep -c 'h_interpolate_in(h_function_text,' "$suite/emitted.c")" -eq 2 ] &&
    [ "$(grep -c 'h_arena_destroy(h_function_text);' "$suite/emitted.c")" -eq 1 ] ||
    fail "direct prints must share one arena with no arena in main"

cat > "$suite/text-exits.hlo" <<'PROGRAM'
func count(n: int) -> int {
    println("down $n");
    if n == 0 { return 0; }
    count(n - 1) + 1;
}
func attempt(value: option[int]) -> option[int] {
    println("try ${1}");
    arena inner {
        println("inner ${2}");
        val n = value?;
        return tag option[int].some(n);
    }
}
func main() {
    println(count(2));
    attempt(tag option[int].none());
    attempt(tag option[int].some(4));
}
PROGRAM
positive function-text-exits "$suite/text-exits.hlo" 'down 2
down 1
down 0
2
try 1
inner 2
try 1
inner 2
'
check_text_cleanup() {
    # Observe both allocation lists before the runtime's atexit handler runs.
    sed '/^    h_f_main();/a\
    if (h_arenas || h_allocations) return 125;
' "$suite/emitted.c" > "$suite/check-text.c"
    grep -q 'if (h_arenas || h_allocations)' "$suite/check-text.c" || fail "missing text cleanup assertion"
    status_is 0 "$cc" -std=c99 -Wall -Wextra -Werror -pedantic -I"$root/runtime" \
        "$suite/check-text.c" -o "$suite/check-text" -lm
    status_is 0 "$suite/check-text"
}
check_text_cleanup
pass function-text-cleanup

cat > "$suite/text-mixed.hlo" <<'PROGRAM'
func show(dest: arena) {
    println("cap ${3}");
}
func create(n: int) -> string {
    println("start $n");
    "saved $n";
}
func main() {
    val saved = create(4);
    println("outside ${1}");
    arena outer {
        arena inner {
            println("inside ${2}");
            relocate(inner, outer);
        }
        show(outer);
    }
    val pool = arena_new();
    arena borrow in pool {
        println("borrow ${4}");
    }
    println(saved);
    for i in 0..2 { println("loop $i"); }
    println("end ${5}");
}
PROGRAM
positive function-text-mixed "$suite/text-mixed.hlo" 'start 4
outside 1
inside 2
cap 3
borrow 4
saved 4
loop 0
loop 1
end 5
'
for destination in dest inner borrow; do
    grep -q "h_interpolate_in(h_v_${destination}_" "$suite/emitted.c" ||
        fail "lost explicit text destination $destination"
done
[ "$(grep -c 'h_interpolate_in(h_function_text,' "$suite/emitted.c")" -eq 3 ] &&
    [ "$(grep -c 'h_interpolate_in(h_iteration_' "$suite/emitted.c")" -eq 1 ] &&
    [ "$(grep -c 'h_interpolate_in(h_result_text,' "$suite/emitted.c")" -eq 1 ] ||
    fail "returned and loop text must use different storage"

cat > "$suite/text-unmarked.hlo" <<'PROGRAM'
func add(n: int) -> int { n + 1; }
func main() {
    val saved = "value 2";
    println(saved);
    print("print "); print(add(2));
    for i in 0..1 { print("loop "); println(i); }
}
PROGRAM
positive function-text-unmarked "$suite/text-unmarked.hlo" 'value 2
print 3loop 0
'
if grep -q 'h_arena_init()' "$suite/emitted.c"; then fail "unmarked function gained an arena"; fi

cat > "$suite/text-local.hlo" <<'PROGRAM'
func inspect(text: string) -> int { text.len; }
func echo(text: string) -> string { text; }
func render(flag: bool) {
    val start = "ab" + "cd";
    var label = if flag { "first $start"; } else { "last " + start; };
    label += "!";
    val piece = text_slice(echo(label), 0, 3);
    val prefix = match piece { some(x) { x; } none { "empty"; } };
    println("$prefix ${inspect(label)}");
    println((start + "x") == "abcdx");
}
func main() {
    render(true);
    render(false);
}
PROGRAM
positive text-local "$suite/text-local.hlo" 'fir 11
true
las 10
true
'
# Neither arm, the slice, nor the user calls should require process storage.
if grep -Eq 'h_(concat|interpolate)\(' "$suite/emitted.c"; then fail "local text escaped"; fi
check_text_cleanup
pass text-local-cleanup

cat > "$suite/text-escape.hlo" <<'PROGRAM'
struct Row { name: string }
func echo(text: string) -> string { text; }
func select(flag: bool) -> option[string] {
    var value = "left" + "!";
    if flag { value = "right ${1}"; }
    val alias = echo(value);
    text_slice(alias, 0, 4);
}
func row(n: int) -> Row {
    val part = "item $n";
    Row { name: part + "!" };
}
func extend() -> string {
    var value = "x" + "y";
    value += "z";
    value;
}
func main() {
    val a = select(false);
    val b = select(true);
    val r = row(7);
    val text = extend();
    match a { some(x) { println(x); } none {} }
    match b { some(x) { println(x); } none {} }
    println(r.name);
    println(text);
}
PROGRAM
positive text-escape "$suite/text-escape.hlo" 'left
righ
item 7!
xyz
'
[ "$(grep -c 'h_concat_in(h_function_text,' "$suite/emitted.c")" -eq 3 ] &&
    [ "$(grep -c 'h_concat_in(h_result_text,' "$suite/emitted.c")" -eq 1 ] &&
    [ "$(grep -c 'h_interpolate_in(h_function_text,' "$suite/emitted.c")" -eq 2 ] ||
    fail "slice, aggregate, or compound assignment lifetime"
check_text_cleanup

cat > "$suite/text-retain.hlo" <<'PROGRAM'
func keep(m: arena, text: string) -> owned[string] in m {
    alloc(m, 1, text);
}
func send(m: arena) -> owned[string] in m {
    val copy = buffer_new(m);
    buffer_append(copy, "retained");
    keep(m, buffer_string(copy));
}
func main() {
    arena m {
        val saved = send(m);
        println(saved[0]);
    }
}
PROGRAM
positive text-retain "$suite/text-retain.hlo" 'retained
'
grep -q 'h_buffer_string(' "$suite/emitted.c" || fail "callee retains snapshot through alloc"

cat > "$suite/text-io.hlo" <<'PROGRAM'
func snapshot() -> string {
    arena scratch {
        val data = buffer_new(scratch);
        buffer_append(data, "saved");
        return buffer_string(data);
    }
}
func main() {
    var local = "";
    arena scratch {
        val data = buffer_new(scratch);
        buffer_append(data, "local");
        local = buffer_string(data);
        buffer_clear(data);
    }
    println(local);
    println(snapshot());
    val path = arg_at(0);
    val bytes = read_file(path);
    println(bytes.len);
    val file = file_open_read(path);
    val line = file_read_line(file);
    file_close(file);
    match line { some(s) { println(s.len); } none { println(0); } }
    val input = read_line();
    match input { some(s) { println(s.len); } none { println(0); } }
}
PROGRAM
status_is 0 "$compiler" emit-c "$suite/text-io.hlo"
cp "$suite/stdout" "$suite/text-io.c"
for helper in buffer_string read_file file_read_line read_line; do
    grep -q "h_${helper}_in(h_function_text" "$suite/text-io.c" || fail "missing local $helper"
done
grep -q 'h_buffer_string_in(h_result_text,' "$suite/text-io.c" || fail "returned snapshot must survive"
status_is 0 "$cc" -std=c99 -Wall -Wextra -Werror -pedantic -I"$root/runtime" \
    "$suite/text-io.c" -o "$suite/text-io" -lm
printf 'a\000b\nend' > "$suite/bytes"
printf '%080d' 1 > "$suite/long-line"
status_is 0 "$suite/text-io" "$suite/bytes" < "$suite/long-line"
printf 'local\nsaved\n7\n3\n80\n' > "$suite/expected"
cmp -s "$suite/expected" "$suite/stdout" || fail "temporary text I/O lengths"
status_is 0 "$suite/text-io" /dev/null < /dev/null
printf 'local\nsaved\n0\n0\n0\n' > "$suite/expected"
cmp -s "$suite/expected" "$suite/stdout" || fail "empty input and EOF"
if [ -n "$artifacts" ]; then sed "s|$suite/|<fixture>/|g" "$suite/text-io.c" > "$artifacts/text-io.raw"; fi
pass text-io

cat > "$suite/text-flow.hlo" <<'PROGRAM'
func fail() -> result[int, string] {
    val error = "bad" + " input";
    val value = tag result[int, string].err(error)?;
    tag result[int, string].ok(value);
}
func chain() -> string {
    val start = "cycle" + "!";
    var result_text = "";
    var prior = start;
    for i in 0..2 {
        result_text = prior;
        prior = "next";
        if i == 0 { break; }
    }
    result_text;
}
func recursive(text: string, n: int) -> string {
    if n == 0 { return text; }
    recursive(text, n - 1);
}
func project() -> string {
    val label = recursive("ab" + "cd", 2);
    val wrapped = text_slice(label, 1, 3);
    match wrapped { some(piece) { piece; } none { ""; } };
}
func main() {
    match fail() { ok(n) { println(n); } err(message) { println(message); } }
    println(chain());
    println(project());
}
PROGRAM
positive text-flow "$suite/text-flow.hlo" 'bad input
cycle!
bc
'
[ "$(grep -c 'h_concat(' "$suite/emitted.c")" -eq 1 ] &&
    grep -q 'h_f_recursive(h_result_text,' "$suite/emitted.c" &&
    grep -q 'payload.second = h_result_copy(h_result_text,' "$suite/emitted.c" ||
    fail "propagation, loop alias or recursive slice lost its source"

cat > "$suite/text-explicit.hlo" <<'PROGRAM'
func report(m: arena, id: int) {
    var label = "id";
    label += ":";
    println(label + " $id");
}
func main() {
    val local = "outside" + "!";
    arena scratch { report(scratch, 42); }
    println(local);
}
PROGRAM
positive text-explicit "$suite/text-explicit.hlo" 'id: 42
outside!
'
[ "$(grep -c 'h_concat_in(h_v_m_' "$suite/emitted.c")" -eq 2 ] &&
    grep -q 'h_interpolate_in(h_v_m_' "$suite/emitted.c" &&
    grep -q 'h_concat_in(h_function_text,' "$suite/emitted.c" ||
    fail "explicit arena must win for concatenation, += and interpolation"

positive iteration-text "$examples/memory/iteration-text.hlo" 'item 0
item 1
item 2
saved 2
'
grep -q 'h_interpolate_in(h_iteration_' "$suite/emitted.c" &&
    grep -q 'h_interpolate_in(h_function_text,' "$suite/emitted.c" ||
    fail "last label must outlive iteration"
check_text_cleanup

cat > "$suite/iteration-exits.hlo" <<'PROGRAM'
func attempt(input: option[int]) -> option[int] {
    for i in 0..2 {
        val msg = "attempt $i";
        arena explicit {
            val owner = arena_new();
            val n = input?;
            println(msg);
            return tag option[int].some(n);
        }
    }
    tag option[int].none();
}
func main() {
    for unused in 0..0 { println("skip $unused"); }
    var i = 0;
    for "n$i" != "n4" {
        i += 1;
        val text = "step $i";
        arena explicit {
            val owner = arena_new();
            if i < 3 { continue; }
            println(text);
        }
    }
    for j in 0..4 {
        val label = "break $j";
        arena nested {
            println(label);
            break;
        }
    }
    attempt(tag option[int].none());
    attempt(tag option[int].some(7));
}
PROGRAM
positive iteration-exits "$suite/iteration-exits.hlo" 'step 3
step 4
break 0
attempt 0
'
check_text_cleanup

cat > "$suite/iteration-conditions.hlo" <<'PROGRAM'
func probe(input: option[int]) -> option[int] {
    for ("xy" + "!").len < input? {
        break;
    }
    tag option[int].some(3);
}
func main() {
    probe(tag option[int].none());
    probe(tag option[int].some(1));
    for i in 0..3 {
        val msg = "outer $i";
        for if i == 0 { continue; } else { ("z" + "!").len == 2; } {
            println(msg);
            break;
        }
    }
}
PROGRAM
positive iteration-conditions "$suite/iteration-conditions.hlo" 'outer 1
outer 2
'
check_text_cleanup

cat > "$suite/iteration-nested.hlo" <<'PROGRAM'
func echo(text: string) -> string { text; }
func main() {
    var saved = "";
    for i in 0..("a" + "b").len {
        var outer = "";
        for j in 0..2 {
            val target = "row $i-$j";
            outer = echo(target);
            val piece = text_slice("keep $i-$j", 0, 8);
            match piece { some(s) { saved = s; } none {} }
            println("inner $j");
        }
        println(outer);
    }
    println(saved);
}
PROGRAM
positive iteration-nested "$suite/iteration-nested.hlo" 'inner 0
inner 1
row 0-1
inner 0
inner 1
row 1-1
keep 1-1
'
outer=$(awk '/HArena \*h_iteration_/ {sub(/^\*/, "", $2); print $2; exit}' "$suite/emitted.c")
[ -n "$outer" ] && grep -q "h_f_echo($outer," "$suite/emitted.c" &&
    grep -q 'h_concat_in(h_function_text,' "$suite/emitted.c" &&
    grep -q 'h_interpolate_in(h_function_text,' "$suite/emitted.c" ||
    fail "outer iteration, range bounds or slice lifetime"
check_text_cleanup

cat > "$suite/iteration-explicit.hlo" <<'PROGRAM'
func main() {
    for i in 0..2 {
        val label = "item $i";
        arena outer {
            arena inner {
                println("explicit $i");
                relocate(inner, outer);
            }
            println(label);
        }
    }
    arena retained {
        for j in 0..2 { println("retained $j"); }
    }
}
PROGRAM
positive iteration-explicit "$suite/iteration-explicit.hlo" 'explicit 0
item 0
explicit 1
item 1
retained 0
retained 1
'
[ "$(grep -c 'HArena \*h_iteration_' "$suite/emitted.c")" -eq 1 ] &&
    grep -q 'h_interpolate_in(h_v_inner_' "$suite/emitted.c" &&
    grep -q 'h_interpolate_in(h_v_retained_' "$suite/emitted.c" ||
    fail "explicit storage must win without redundant iteration arenas"
check_text_cleanup

positive collection-text "$examples/memory/collection-text.hlo" 'row 1
edited
'
cat >"$suite/element-text.hlo" <<'HELIO'
struct Row { names: [string; 2], detail: option[string] }
func initial(n: int) -> Row {
    println(n);
    Row { names: ["left $n", ""], detail: tag option[string].some("detail $n") };
}
func records(n: int) -> owned[Row] {
    var rows = alloc(2, initial(n));
    array_push(rows, rows[0]);
    rows[0].names[0] = "changed $n";
    rows[0].names[0] += "!";
    rows;
}
func read(rows: view[Row]) -> string { rows[0].names[0]; }
func main() {
    var saved = "";
    var popped = "";
    for i in 0..3 {
        var rows = records(i);
        saved = read(slice(rows, 0, 1));
        val row = array_pop(rows);
        popped = match row.detail { some(s) { s; } none { ""; } };
        println(row.names[0]);
        println(row.names[1].len);
    }
    println(saved);
    println(popped);
    var bytes = alloc(1, "a\0b");
    array_push(bytes, bytes[0]);
    println(array_pop(bytes).len);
    val failure = tag result[int, option[string]].err(tag option[string].some(saved));
    var results = alloc(1, failure);
    match array_pop(results) {
        ok(n) { println(n); }
        err(reason) { match reason { some(s) { println(s); } none { println("missing"); } } }
    }
}
HELIO
positive element-text "$suite/element-text.hlo" '0
left 0
0
1
left 1
0
2
left 2
0
changed 2!
detail 2
3
changed 2!
'
grep -q "h_result_copy(h_result_owned," "$suite/emitted.c" &&
    grep -q "h_result_copy(h_v_rows_.*\.arena," "$suite/emitted.c" ||
    fail "text stores must use the backing arena"
check_text_cleanup

positive fresh-collections "$examples/memory/fresh-collections.hlo" '7
row 0
row 1
9
'
grep -q 'h_arena_fill(h_result_owned,' "$suite/emitted.c" &&
    grep -q 'h_f_samples(h_function_text,' "$suite/emitted.c" &&
    [ "$(grep -c 'h_arena_destroy(h_function_text);' "$suite/emitted.c")" -eq 1 ] &&
    ! grep -Eq 'h_arena_destroy\(h_result_owned\)|h_result_copy' "$suite/emitted.c" ||
    fail 'fresh result must borrow the caller arena'
check_text_cleanup

cat > "$suite/fresh-forward.hlo" <<'PROGRAM'
func forward(n: int = 0) -> owned[int] { even(n); }
func even(n: int) -> owned[int] {
    if n == 0 { return alloc(0, 0); }
    odd(n - 1);
}
func odd(n: int) -> owned[int] { even(n - 1); }
func fresh(n: int) -> owned[buffer] {
    val scratch = buffer_new();
    buffer_append(scratch, "row $n");
    val out = buffer_with_capacity(0);
    buffer_append(out, buffer_string(scratch));
    out;
}
func choose(n: option[int]) -> owned[int] {
    val count = n? else return forward();
    if count == 0 { alloc(1, 4); } else { alloc(count, 5); };
}
func copyFirst(items: [int]) -> owned[int] { alloc(items.len, items[0]); }
func main() {
    var a = forward(n: 4);
    array_push(a, 19);
    println(a[0]);
    for i in 0..2 {
        val b = fresh(i);
        buffer_append(b, "!");
        println(buffer_string(b));
    }
    var empty = choose(tag option[int].none());
    array_push(empty, 8);
    println(empty[0]);
    println(choose(tag option[int].some(0))[0]);
    println(choose(tag option[int].some(1))[0]);
    println(copyFirst([6])[0]);
    println(copyFirst([7, 8])[1]);
}
PROGRAM
positive fresh-forward "$suite/fresh-forward.hlo" '19
row 0!
row 1!
8
4
5
6
7
'
grep -q 'h_f_even(h_result_owned,' "$suite/emitted.c" &&
    grep -q 'h_f_odd(h_result_owned,' "$suite/emitted.c" &&
    grep -q 'h_f_forward(h_result_owned,' "$suite/emitted.c" &&
    grep -q 'h_f_fresh(h_iteration_' "$suite/emitted.c" &&
    grep -q 'h_buffer_new(h_function_text)' "$suite/emitted.c" &&
    grep -q 'h_buffer_with_capacity(h_result_owned,' "$suite/emitted.c" &&
    ! grep -Eq 'h_f_.*\(NULL|h_arena_destroy\(h_result_owned\)|h_result_copy' "$suite/emitted.c" ||
    fail 'fresh forwarding, scratch or iteration destination'
check_text_cleanup

cat > "$suite/fresh-moves.hlo" <<'PROGRAM'
func bytes() -> owned[buffer] { buffer_new(); }
func build(n: int) -> owned[int] {
    for i in 0..n {
        val temp = bytes();
        buffer_append(temp, "hello");
        var xs = alloc(0, 0);
        array_push(xs, buffer_len(temp));
        val moved = xs;
        return moved;
    }
    alloc(1, 2);
}
func select() -> owned[int] {
    val box = tag option[owned[int]].some(build(1));
    match box { some(data) { data; } none { build(0); } };
}
func main() {
    var saved = slice(alloc(1, 0), 0, 1);
    for i in 0..2 {
        val x = select();
        saved = slice(x, 0, 1);
        bytes();
    }
    println(saved[0]);
}
PROGRAM
positive fresh-moves "$suite/fresh-moves.hlo" '5
'
grep -q 'h_f_select(h_function_text)' "$suite/emitted.c" &&
    grep -q 'h_f_build(h_result_owned,' "$suite/emitted.c" &&
    grep -q 'h_f_bytes(h_iteration_' "$suite/emitted.c" ||
    fail 'retained fresh slice and discarded buffer require different lifetimes'
check_text_cleanup

fresh_error='owned result must come from a fresh automatic allocation'
source='func bad(x: owned[int]) -> owned[int] { x; } func main() {}'
negative fresh-parameter "$source" 1:41 "$fresh_error" "$source" '                                        ^'
source='func bad() -> owned[int] { arena a { return alloc(a, 1, 0); } } func main() {}'
negative fresh-explicit "$source" 1:45 "$fresh_error" "$source" '                                            ^^^^^'
source='func bad(a: arena) -> owned[int] { if true { alloc(1, 0); } else { alloc(a, 1, 0); }; } func main() {}'
negative fresh-mixed "$source" 1:36 "$fresh_error" "$source" '                                   ^^'
source='func bad(m: arena) -> owned[int] { val n = tag option[int].none()? else return alloc(m, 0, 0); alloc(n, 0); } func main() {}'
negative fresh-fallback "$source" 1:80 "$fresh_error" "$source" '                                                                               ^^^^^'
source='func one() -> owned[int] { two(); } func two() -> owned[int] { one(); } func main() {}'
negative fresh-cycle "$source" 1:6 'owned result has no concrete fresh allocation' "$source" '     ^^^'
source='func bad() -> owned[int] { return bad(); alloc(1, 0); } func main() {}'
negative fresh-dead "$source" 1:6 'owned result has no concrete fresh allocation' "$source" '     ^^^'
source='func bad() -> owned[int] { var x = alloc(1, 0); x = bad(); x; } func main() {}'
negative fresh-overwritten "$source" 1:6 'owned result has no concrete fresh allocation' "$source" '     ^^^'
source='func f() -> owned[int] { alloc(1, 0); } func main() { val b = f(); val a = b; println(b.len); }'
negative fresh-moved "$source" 1:87 "use of moved owned handle 'b'" "$source" '                                                                                      ^'

positive nested-collections "$examples/memory/iteration-collections.hlo" '2
12
'
outer=$(awk '/HArena \*h_iteration_/ { print substr($2, 2); exit }' "$suite/emitted.c")
[ -n "$outer" ] && [ "$(grep -c "h_arena_fill($outer," "$suite/emitted.c")" -eq 2 ] &&
    [ "$(grep -c 'HArena \*h_iteration_' "$suite/emitted.c")" -eq 2 ] &&
    grep -q 'h_buffer_new(h_iteration_' "$suite/emitted.c" &&
    ! grep -q "h_buffer_new($outer)\|h_function_text" "$suite/emitted.c" ||
    fail 'slice must retain its producer in the outer iteration only'
check_text_cleanup

cat > "$suite/collection-joins.hlo" <<'PROGRAM'
func main() {
    var saved = slice(alloc(1, 0), 0, 1);
    var previous = saved;
    var bytes = buffer_new();
    var snapshot = "";
    for i in 0..3 {
        previous = saved;
        val owner = if i == 1 { alloc(1, 8); } else { alloc(1, i); };
        val moved = owner;
        val tagView = tag option[view[int]].some(slice(moved, 0, 1));
        saved = match tagView { some(v) { v; } none { previous; } };
        bytes = buffer_with_capacity(0);
        buffer_append(bytes, "saved $i");
        val temp = buffer_new();
        buffer_append(temp, "copy $i");
        snapshot = buffer_string(temp);
    }
    println(previous[0]);
    println(saved[0]);
    println(buffer_string(bytes));
    println(snapshot);
}
PROGRAM
positive collection-joins "$suite/collection-joins.hlo" '8
2
saved 2
copy 2
'
[ "$(grep -c 'h_arena_fill(h_function_text,' "$suite/emitted.c")" -eq 3 ] &&
    grep -q 'h_buffer_with_capacity(h_function_text,' "$suite/emitted.c" &&
    grep -q 'h_buffer_new(h_iteration_' "$suite/emitted.c" &&
    [ "$(grep -c 'h_buffer_string_in(h_function_text,' "$suite/emitted.c")" -eq 2 ] ||
    fail 'branch sources and snapshots need independent storage'
check_text_cleanup

cat > "$suite/collection-exits.hlo" <<'PROGRAM'
func attempt(input: option[int]) -> option[int] {
    for alloc(1, 0).len == 1 {
        val b = buffer_new();
        buffer_append(b, "hello");
        val n = input?;
        return tag option[int].some(n);
    }
    tag option[int].none();
}
func grow(input: owned[int]) -> int {
    var items = input;
    array_push(items, 3);
    items[0];
}
func main() {
    attempt(tag option[int].none());
    attempt(tag option[int].some(1));
    var i = 0;
    for buffer_len(buffer_new()) == 0 && i < 3 {
        i += 1;
        if i == 1 { continue; }
        println(grow(alloc(0, 0)));
    }
    for j in 0..alloc(3, 0).len {
        val scratch = buffer_with_capacity(0);
        buffer_append(scratch, "ok");
        println(buffer_len(scratch));
        break;
    }
}
PROGRAM
positive collection-exits "$suite/collection-exits.hlo" '3
3
2
'
[ "$(grep -c 'h_arena_fill(h_iteration_' "$suite/emitted.c")" -eq 2 ] &&
    [ "$(grep -c 'h_arena_fill(h_function_text,' "$suite/emitted.c")" -eq 1 ] ||
    fail 'loop conditions repeat and range bounds run once'
check_text_cleanup

source='func main() { var v = slice(alloc(1, 0), 0, 1); arena a { var xs = alloc(1, 0); xs = alloc(a, 1, 1); v = slice(xs, 0, 1); } }'
negative mixed-collection-escape "$source" 1:106 'scoped value would escape its arena' "$source" '                                                                                                         ^^^^^'
source='func main() { val xs = alloc(1, 2); for i in 0..2 { val moved = xs; } }'
negative outer-collection-move "$source" 1:65 'cannot move an outer owned handle in a repeating loop' "$source" '                                                                ^^'
source='func f(m: arena) -> owned[int] in m { val x = tag option[int].none()? else return alloc(1, 0); alloc(m, x, 0); } func main() {}'
negative fallback-collection-escape "$source" 1:83 'scoped value would escape its arena' "$source" '                                                                                  ^^^^^'
source='func f(m: arena) -> result[int, owned[int]] in m { val x = tag result[int, owned[int]].err(alloc(1, 0))?; f(m); } func main() {}'
negative propagated-collection-escape "$source" 1:104 'cannot propagate scoped storage from 1:92 outside its arena' "$source" '                                                                                                       ^'

# Sample live chunk capacity at each print, immediately after allocation.
# Count before atexit cleanup and reject process allocations on every trip.
cat > "$suite/iteration-space.hlo" <<'PROGRAM'
func main() {
    val count = if arg_count() == 0 { 1000; } else { 100000; };
    for i in 0..count {
        var values = alloc(0, 0);
        array_push(values, i);
        val bytes = buffer_with_capacity(0);
        buffer_append(bytes, "item ");
        buffer_append(bytes, "value");
        println("item $i");
    }
}
PROGRAM
status_is 0 "$compiler" emit-c "$suite/iteration-space.hlo"
cat > "$suite/iteration-space.c" <<'C'
#include "helio_rt.h"
static size_t calls, peak;
static void sample(HString value) {
    if (h_allocations || !h_arenas || h_arenas->outer) exit(121);
    size_t live = 0;
    for (HArenaChunk *chunk = h_arenas->chunks; chunk; chunk = chunk->next)
        live += chunk->capacity;
    if (!live || (peak && live > peak)) exit(122);
    if (live > peak) peak = live;
    calls++;
    h_print_string(value);
}
#define h_print_string sample
C
sed '/^    h_f_main();/a\
    if (h_arenas || h_allocations || calls != (argc == 1 ? 1000u : 100000u)) return 123;\
    fprintf(stderr, "%zu\\n", peak);
' "$suite/stdout" >> "$suite/iteration-space.c"
status_is 0 "$cc" -std=c99 -Wall -Wextra -Werror -pedantic -I"$root/runtime" \
    "$suite/iteration-space.c" -o "$suite/iteration-space" -lm
"$suite/iteration-space" >/dev/null 2>"$suite/short-peak" || fail "short iteration allocation check"
"$suite/iteration-space" long >/dev/null 2>"$suite/long-peak" || fail "long iteration allocation check"
[ -s "$suite/short-peak" ] && cmp -s "$suite/short-peak" "$suite/long-peak" ||
    fail "iteration storage grew with trip count"
pass iteration-bounded-space

positive caller-text "$examples/memory/caller-text.hlo" 'Hello, Helio!
Hello, guest 0!
Hello, guest 1!
'
grep -q 'h_f_greet(h_function_text,' "$suite/emitted.c" &&
    grep -q 'h_f_greet(h_iteration_' "$suite/emitted.c" &&
    grep -q 'h_interpolate_in(h_result_text,' "$suite/emitted.c" ||
    fail "caller must select the greeting destination"
check_text_cleanup

cat > "$suite/result-direct.hlo" <<'PROGRAM'
func forward(n: int) -> string {
    if n == 0 { greet(); } else { forward(n - 1); };
}
func greet(name: string = "Helio", mark: string = "!") -> string {
    "Hello, $name$mark";
}
func mark(n: int) -> string {
    println(n);
    "[$n]";
}
func literal() -> string { "static"; }
func main() {
    var saved = "";
    arena scratch {
        saved = greet(mark: mark(1), name: mark(2));
        println("explicit ${1}");
    }
    println(saved);
    println(forward(2));
    println(literal());
    for i in 0..2 { println(greet(name: "you", mark: ".")); }
}
PROGRAM
positive result-direct "$suite/result-direct.hlo" '1
2
explicit 1
Hello, [2][1]
Hello, Helio!
static
Hello, you.
Hello, you.
'
grep -q 'h_f_forward(h_result_text,' "$suite/emitted.c" &&
    grep -q 'h_f_greet(h_result_text,' "$suite/emitted.c" &&
    grep -q 'h_interpolate_in(h_v_scratch_' "$suite/emitted.c" ||
    fail "forwarded, recursive or explicit destination"
if grep -q 'h_result_copy(' "$suite/emitted.c"; then fail "direct results should not be copied"; fi
check_text_cleanup

cat > "$suite/result-aggregate.hlo" <<'PROGRAM'
struct Row { names: [string; 2], detail: option[string] }
func row(n: int) -> Row {
    Row { names: ["left $n", "right $n"], detail: tag option[string].some("detail $n") };
}
func wrap(value: Row, ok: bool) -> result[Row, Row] {
    if ok { tag result[Row, Row].ok(value); }
    else { tag result[Row, Row].err(value); };
}
func pass(value: result[Row, Row]) -> result[Row, Row] { value; }
func check(n: int) -> result[string, Row] {
    val item = pass(wrap(row(n), n == 1))?;
    tag result[string, Row].ok(item.names[1]);
}
func names(value: [string; 2]) -> [string; 2] { value; }
func first(value: [string]) -> string { value[0]; }
func main() {
    for i in 0..2 {
        match check(i) {
            ok(text) { println(text); }
            err(r) {
                println(first(names(r.names)));
                match r.detail { some(msg) { println(msg); } none {} }
            }
        }
    }
}
PROGRAM
positive result-aggregate "$suite/result-aggregate.hlo" 'left 0
detail 0
right 1
'
check_text_cleanup

cat > "$suite/result-alias.hlo" <<'PROGRAM'
func identity(value: string) -> string { value; }
func slice_of(n: int) -> option[string] {
    val base = "x$n\0end";
    text_slice(base, 1, 6);
}
func fail(n: int) -> result[string, string] {
    val x = tag option[int].none()? else return tag result[string, string].err("error $n");
    tag result[string, string].ok("value $x");
}
func main() {
    for i in 0..2 {
        val part = slice_of(i);
        match part {
            some(s) { println(identity(s) == "$i\0end"); }
            none { println(false); }
        }
        match fail(i) { ok(x) { println(x); } err(s) { println(s); } }
    }
}
PROGRAM
positive result-alias "$suite/result-alias.hlo" 'true
error 0
true
error 1
'
check_text_cleanup

cat > "$suite/result-retained.hlo" <<'PROGRAM'
func join(name: string) -> string { name + "!"; }
func alias(name: string) -> string { name; }
func make(i: int) -> string { "item $i"; }
func store(m: arena, name: string) -> owned[string] in m { alloc(m, 1, name); }
func retained(m: arena) -> owned[string] in m {
    store(m, alias(join(make(8))));
}
func scoped(m: arena, name: string) -> string in m { "scope $name"; }
func main() {
    arena m {
        val saved = retained(m);
        println(saved[0]);
        println(scoped(m, "label"));
        println(store(m, make(9))[0]);
        println(store(m, join("kept"))[0]);
    }
}
PROGRAM
positive result-retained "$suite/result-retained.hlo" 'item 8!
scope label
item 9
kept!
'
for helper in alias make join; do
    grep -q "h_f_${helper}(NULL," "$suite/emitted.c" || fail "retained $helper result"
done
grep -q 'h_f_scoped(HArena \* h_v_m_' "$suite/emitted.c" || fail "explicit string result ABI"

cat > "$suite/result-side-effect.hlo" <<'PROGRAM'
func decorate(n: int) -> string { "kept $n"; }
func publish(data: owned[string], text: string) -> string {
    var slot = data;
    slot[0] = text;
    text;
}
func main() {
    arena m {
        val arr = alloc(m, 1, "");
        println(publish(arr, decorate(4)));
    }
}
PROGRAM
positive result-side-effect "$suite/result-side-effect.hlo" 'kept 4
'
grep -q 'h_f_decorate(NULL,' "$suite/emitted.c" &&
    grep -q 'h_f_publish(h_function_text,' "$suite/emitted.c" ||
    fail "return copying must not shorten a retained argument"

cat > "$suite/result-owner.hlo" <<'PROGRAM'
struct Record { pool: arena_owner, label: string }
func build(n: int) -> Record {
    Record { pool: arena_new(), label: "record $n" };
}
func main() {
    val value = build(9);
    println(value.label);
}
PROGRAM
positive result-owner "$suite/result-owner.hlo" 'record 9
'
if grep -q 'h_result_text' "$suite/emitted.c"; then fail "owner struct gained a result arena"; fi
grep -q 'h_interpolate(' "$suite/emitted.c" || fail "owner label must outlive the producer"

# Inspect the live allocation before each print and before atexit. Each
# iteration must contain exactly the bytes of the directly returned string.
cat > "$suite/result-space.hlo" <<'PROGRAM'
func greeting(n: int) -> string { "hello $n"; }
func main() {
    for i in 0..100000 { println(greeting(i)); }
}
PROGRAM
status_is 0 "$compiler" emit-c "$suite/result-space.hlo"
cat > "$suite/result-space.c" <<'C'
#include "helio_rt.h"
static size_t printed;
static void sample_result(HString value) {
    HArenaChunk *chunk = h_arenas ? h_arenas->chunks : NULL;
    if (h_allocations || !chunk || h_arenas->outer || chunk->next ||
        chunk->used != value.len || (const void *)chunk->data != value.data) exit(120);
    printed++;
    h_print_string(value);
}
#define h_print_string sample_result
C
sed '/^    h_f_main();/a\
    if (h_arenas || h_allocations || printed != 100000) return 121;
' "$suite/stdout" >> "$suite/result-space.c"
grep -q 'printed != 100000' "$suite/result-space.c" || fail "missing result cleanup check"
status_is 0 "$cc" -std=c99 -Wall -Wextra -Werror -pedantic -I"$root/runtime" \
    "$suite/result-space.c" -o "$suite/result-space" -lm
"$suite/result-space" >/dev/null 2>"$suite/stderr" || fail "unbounded or copied greeting result"
pass result-bounded-space


dataset='struct D { p: arena_owner, a: owned[int] in p }'
source='struct D { p: arena_owner, a: owned[int] in q } func main() {}'
negative owner-struct-invalid-link "$source" 1:45 'field association must name an arena_owner field' "$source" '                                            ^'
source="$dataset func f() -> D { val p = arena_new(); arena m in p { arena n { return D { p: p, a: alloc(n, 1, 0) }; } } } func main() {}"
negative owner-struct-wrong-arena "$source" 1:131 'field does not belong to the supplied arena owner' "$source" '                                                                                                                                  ^^^^^'
source="$dataset func f(d: D) { val x = d; println(d.a[0]); } func main() {}"
negative owner-struct-moved "$source" 1:83 "use of moved owner struct 'd'" "$source" '                                                                                  ^'
source="$dataset func f(d: D) { arena_destroy(d.p); } func main() {}"
negative owner-struct-destroy-field "$source" 1:80 'cannot extract an arena owner from its struct' "$source" '                                                                               ^'
source="$dataset func f(d: D) { val x = d.a; } func main() {}"
negative owner-struct-extract "$source" 1:74 'cannot extract an arena-backed field from its owner struct' "$source" '                                                                         ^'
source="$dataset func f(d: D) { val x = [d]; } func main() {}"
negative owner-struct-array "$source" 1:73 'array element cannot be a scoped value' "$source" '                                                                        ^'
source="$dataset func f(d: D) { var x = d; x.a[0] = 2; } func main() {}"
negative owner-struct-write "$source" 1:82 'replace the whole owner struct instead of a field' "$source" '                                                                                 ^'
source="$dataset func f() -> D { val p = arena_new(); arena m in p { val x = alloc(m, 1, 1); val d = D { p: p, a: x }; return d; } } func main() {}"
negative owner-struct-active-borrow "$source" 1:140 'arena owner is borrowed' "$source" '                                                                                                                                           ^'
source="$dataset func take(d: D) -> int { 0; } func f(d: D) { println(d.a[take(d)]); } func main() {}"
negative owner-struct-index-move "$source" 1:111 'cannot move an owner struct during indexing' "$source" '                                                                                                              ^'
source="$dataset func f() -> D { arena n { val p = arena_new(); arena m in p { var x = alloc(m, 1, 1); x = alloc(n, 1, 1); return D { p: p, a: x }; } } } func main() {}"
negative owner-struct-reassigned "$source" 1:175 'field does not belong to the supplied arena owner' "$source" '                                                                                                                                                                              ^'
source="$dataset func f(d: D) { if true { val x = d; } println(d.a.len); } func main() {}"
negative owner-struct-conditional "$source" 1:95 "use of moved owner struct 'd'" "$source" '                                                                                              ^'
source='struct D { p: arena_owner, a: owned[string] in p } func main() {}'
negative owner-struct-text-element "$source" 1:28 'arena-backed field elements cannot contain strings' "$source" '                           ^'

positive arena-owner "$examples/memory/arena-owner.hlo" '42
still alive
'
cat > "$suite/owner-exits.hlo" <<'PROGRAM'
func choose(a: arena_owner, use: bool) -> arena_owner {
    if use { return a; }
    arena_new();
}
func main() {
    var a = arena_new();
    arena m in a {
        arena scratch {
            val another = arena_new();
            val x = alloc(scratch, 2, 9);
            relocate(scratch, m);
            println(x[0]);
        }
    }
    a = choose(arena_new(), true);
    val b = if true { a; } else { arena_new(); };
    for i in 0..3 {
        val pool = choose(arena_new(), false);
        arena p in pool {
            if i == 0 { continue; }
            println(alloc(p, 1, i)[0]);
            break;
        }
    }
    arena m in b { println(alloc(m, 1, 5)[0]); }
}
PROGRAM
positive owner-exits "$suite/owner-exits.hlo" '9
1
5
'
negative owner-moved 'func main() { val a = arena_new(); val b = a; arena_destroy(a); }' 1:61 \
    "use of moved arena owner 'a'" 'func main() { val a = arena_new(); val b = a; arena_destroy(a); }' '                                                            ^'
negative owner-borrow 'func main() { val a = arena_new(); arena m in a { arena_destroy(a); } }' 1:65 \
    'arena owner is borrowed' 'func main() { val a = arena_new(); arena m in a { arena_destroy(a); } }' '                                                                ^'
negative owner-relocate 'func main() { val a = arena_new(); arena b { arena m in a { relocate(m, b); } } }' 1:70 \
    'cannot relocate a borrowed arena' 'func main() { val a = arena_new(); arena b { arena m in a { relocate(m, b); } } }' '                                                                     ^'
negative owner-tag 'func main() { val a = arena_new(); val x = tag option[arena_owner].some(a); }' 1:48 \
    'arena owner cannot be a tagged payload' 'func main() { val a = arena_new(); val x = tag option[arena_owner].some(a); }' '                                               ^^^^^^'
negative owner-array 'func main() { val a = arena_new(); val x = [a]; }' 1:45 \
    'array element cannot be a scoped value' 'func main() { val a = arena_new(); val x = [a]; }' '                                            ^'
negative owner-buffer 'func main() { val a = arena_new(); arena b { val x = alloc(b, 1, a); } }' 1:66 \
    'buffer element must be a value type' 'func main() { val a = arena_new(); arena b { val x = alloc(b, 1, a); } }' '                                                                 ^'
escape='func fill(m: arena) -> owned[int] in m { alloc(m, 1, 0); } func main() { val a = arena_new(); arena b { var x = alloc(b, 1, 0); arena m in a { x = fill(m); } } }'
negative owner-associated-escape "$escape" 1:148 'scoped value would escape its arena' "$escape" '                                                                                                                                                   ^^^^'

positive arena-allocation-and-owned-moves "$examples/memory/arena_allocation_and_owned_moves.hlo" 'initializer evaluated
length: 3, last: 7
previous: 0
9
'
positive read-only-views-and-subslices "$examples/memory/read_only_views_and_subslices.hlo" 'middle length: 2
last value: 8
empty length: 0
moved length: 4, view still reads: 8
'
positive arena-lifetimes-and-scope-exits "$examples/memory/arena_lifetimes_and_scope_exits.hlo" '7
2
'
cat > "$suite/scoped-temporary-text.hlo" <<'PROGRAM'
func main() {
    arena scratch {
        val name = "Helio";
        val greeting = "hello, " + name;
        println("$greeting!");
        println("${greeting.len} bytes");
    }
}
PROGRAM
positive scoped-temporary-text "$suite/scoped-temporary-text.hlo" 'hello, Helio!
12 bytes
'
cat > "$suite/scoped-temporary-text-return.hlo" <<'PROGRAM'
func decorate(memory: arena, name: string) -> string in memory {
    "hello, " + name;
}

func main() {
    arena memory { println(decorate(memory, "Helio")); }
}
PROGRAM
positive scoped-temporary-text-associated-return "$suite/scoped-temporary-text-return.hlo" 'hello, Helio
'
negative scoped-temporary-text-escape 'func main() { var saved = ""; arena scratch { saved = "hello, " + "Helio"; } }' 1:65 \
    'scoped value would escape its arena' 'func main() { var saved = ""; arena scratch { saved = "hello, " + "Helio"; } }' '                                                                ^'
negative scoped-temporary-text-return 'func make() -> string { arena scratch { return "hello, " + "Helio"; } } func main() {}' 1:58 \
    'scoped value would escape its arena' 'func make() -> string { arena scratch { return "hello, " + "Helio"; } } func main() {}' '                                                         ^'
positive reusable-buffers "$examples/memory/reusable_buffers.hlo" 'Helio
111
Heli
reused
'
cat > "$suite/buffer-api.hlo" <<'PROGRAM'
func main() {
    arena outer {
        var b = buffer_new(outer);
        println(buffer_len(b));
        println(buffer_capacity(b));
        for i in 0..100 { buffer_push(b, 65); }
        println(buffer_len(b));
        println(buffer_capacity(b) >= 100);
        println(buffer_pop(b));
        println(buffer_len(b));
        val saved = buffer_string(b);
        buffer_clear(b);
        println(buffer_len(b));
        buffer_append(b, "ok");
        println(buffer_string(b));
        println(saved.len);
        arena inner {
            var nested = buffer_with_capacity(inner, 1);
            buffer_append(nested, "in");
            println(buffer_string(nested));
        }
    }
}
PROGRAM
positive buffer-api "$suite/buffer-api.hlo" '0
0
100
true
65
99
0
ok
99
in
'
negative buffer-byte-literal 'func main() { arena a { var b = buffer_new(a); buffer_push(b, 256); } }' 1:63 \
    'buffer byte must be in 0..255' 'func main() { arena a { var b = buffer_new(a); buffer_push(b, 256); } }' '                                                              ^^^'
negative buffer-moved 'func main() { arena a { val b = buffer_new(a); val moved = b; buffer_len(b); } }' 1:74 \
    "use of moved owned handle 'b'" 'func main() { arena a { val b = buffer_new(a); val moved = b; buffer_len(b); } }' '                                                                         ^'
negative buffer-arena-escape 'func main() { arena a { var out = buffer_new(a); arena b { out = buffer_new(b); } } }' 1:66 \
    'scoped value would escape its arena' 'func main() { arena a { var out = buffer_new(a); arena b { out = buffer_new(b); } } }' '                                                                 ^^^^^^^^^^'
cat > "$suite/buffer-dynamic-byte.hlo" <<'PROGRAM'
func main() { arena a { var b = buffer_new(a); var byte = 256; buffer_push(b, byte); } }
PROGRAM
status_is 0 "$compiler" build "$suite/buffer-dynamic-byte.hlo" -o "$suite/buffer-dynamic-byte"
status_is 1 "$suite/buffer-dynamic-byte"
printf '%s\n' 'buffer byte must be in 0..255' > "$suite/expected"
cmp -s "$suite/expected" "$suite/stderr" || fail 'buffer dynamic byte trap'
pass buffer-dynamic-byte
cat > "$suite/buffer-empty-pop.hlo" <<'PROGRAM'
func main() { arena a { var b = buffer_new(a); buffer_pop(b); } }
PROGRAM
status_is 0 "$compiler" build "$suite/buffer-empty-pop.hlo" -o "$suite/buffer-empty-pop"
status_is 1 "$suite/buffer-empty-pop"
printf '%s\n' 'cannot pop an empty buffer' > "$suite/expected"
cmp -s "$suite/expected" "$suite/stderr" || fail 'buffer empty pop trap'
pass buffer-empty-pop
positive option-value-or-absence "$examples/recoverable-errors/option_value_or_absence.hlo" 'Tuesday
no day at that index
'
positive nested-tags-and-scoped-payloads "$examples/recoverable-errors/nested_tags_and_scoped_payloads.hlo" 'reading: 7
no reading
sensor unavailable
42
'
positive fallible-early-return "$examples/recoverable-errors/fallible_early_return.hlo" 'day: Tuesday
no day
12
not an integer
'
positive printing-to-stdout "$examples/io/printing_to_stdout.hlo" 'Answer: 42
2.5
true

'
positive command-line-arguments "$examples/io/command_line_arguments.hlo" 'arguments: 0
'
printf 'arguments: 2\n0: [Helio world]\n1: []\n' > "$suite/expected"
for executable in "$suite/native output" "$suite/from-c"; do
    status_is 0 "$executable" "Helio world" ""
    cmp -s "$suite/expected" "$suite/stdout" && [ ! -s "$suite/stderr" ] ||
        fail "command-line arguments example with explicit arguments"
done
pass command-line-arguments-with-values

positive copy-whole-file "$examples/io/copy_whole_file.hlo" 'Usage: copy-whole-file INPUT OUTPUT
'
printf 'hello\000Helio\n' > "$suite/example-input"
printf 'File copied.\n' > "$suite/expected"
for executable in "$suite/native output" "$suite/from-c"; do
    printf 'previous contents that must be truncated\n' > "$suite/example-output"
    status_is 0 "$executable" "$suite/example-input" "$suite/example-output"
    cmp -s "$suite/expected" "$suite/stdout" && [ ! -s "$suite/stderr" ] &&
        cmp -s "$suite/example-input" "$suite/example-output" || fail "whole-file copy example"
done
pass copy-whole-file-with-paths

positive process-exit-status "$examples/io/process_exit_status.hlo" 'Returning status 3 from main.
' 3
for executable in "$suite/native output" "$suite/from-c"; do
    status_is 2 "$executable" immediate
    [ ! -s "$suite/stdout" ] && [ ! -s "$suite/stderr" ] || fail "immediate exit example"
done
pass process-exit-status-immediate

positive integer-math-helpers "$examples/math/integer_math_helpers.hlo" 'abs: 7
min: -4, max: 7
clamp: 20
gcd: 6, lcm: 126
integer square root: 7
'
positive float-math-and-constants "$examples/math/float_math_and_constants.hlo" 'abs: 2.5, clamp: 1
floor: -3, ceiling: -2, round: -3
square root: 9, power: 256
sin(0): 0, cos(PI): -1
E is between 2 and 3: true
'
cat > "$suite/block-comments.hlo" <<'PROGRAM'
/* Block comments end at the first */ import/* module */math;
/**/func/* between tokens */main() {
    println(8/**//2);
    println("/* literal */");
    // The following /* inside a line comment does nothing.
    println("${isqrt(16) /* } // " /* remain comment text
        until the first closing delimiter */ + 1}");
}/* trailing comment */
PROGRAM
positive block-comments "$suite/block-comments.hlo" '4
/* literal */
5
'
positive is-prime-example "$examples/algorithms/primality_by_trial_division.hlo" '-7: false
0: false
1: false
2: true
3: true
4: false
17: true
25: false
49: false
97: true
221: false
'
positive sieve-example "$examples/algorithms/sieve_of_eratosthenes.hlo" '2 3 5 7 11 13 17 19 23 29
10 primes up to 30
'
positive math-demo-example "$examples/math/named_arguments_in_math.hlo" 'gcd(42, 18) = 6
lcm(42, 18) = 126
clamp_int = 20
clamp_float = 1
sqrt(81) = 9
sin(0) = 0
cos(angle) = -1
pow(2, 8) = 256
angle is PI: true
'

positive recoverable-errors-example "$examples/recoverable-errors/result_success_and_error.hlo" 'half: 21
error: expected an even integer
'

cat > "$suite/text-parsing-boundaries.hlo" <<'PROGRAM'
func byte_or_missing(text: string, index: int) {
    match text_byte(text, index) {
        some(value) { println(value); }
        none { println(-1); }
    }
}
func slice_length(text: string, start: int, end: int) {
    match text_slice(text, start, end) {
        some(value) { println(value.len); }
        none { println(-1); }
    }
}
func integer(text: string) {
    match parse_int(text) { some(value) { println(value); } none { println(-1); } }
}
func floating(text: string) {
    match parse_float(text) { some(value) { println(value); } none { println(-1.0); } }
}
func main() {
    val bytes = "\0x";
    byte_or_missing(bytes, 0);
    byte_or_missing(bytes, bytes.len);
    slice_length(bytes, 0, 0);
    slice_length(bytes, bytes.len, bytes.len);
    slice_length(bytes, 1, 0);
    slice_length(bytes, 0, bytes.len + 1);
    integer("+17");
    integer("");
    integer("12x");
    integer("9223372036854775808");
    floating(".5");
    floating("1e9999");
    floating("0x1");
    floating("1.0x");
}
PROGRAM
positive text-parsing-boundaries "$suite/text-parsing-boundaries.hlo" '0
-1
0
0
-1
-1
17
-1
-1
-1
0.5
-1
-1
-1
'

cat > "$suite/tagged-values.hlo" <<'PROGRAM'
struct Reading { value: option[int] }

func sample(found: bool) -> option[int] {
    println("sample");
    if found { tag option[int].some(42); } else { tag option[int].none(); };
}

func render(reading: Reading = Reading { value: tag option[int].none() }) -> int {
    match reading.value {
        none { return -1; }
        some(value) { value; }
    };
}

func main() {
    val readings = [Reading { value: sample(true) }, Reading { value: sample(false) }];
    for i in 0..readings.len { println(render(readings[i])); }
    println(render());
    val nested = tag result[string, option[int]].err(tag option[int].some(9));
    match nested {
        err(optional) {
            match optional { some(value) { println(value); } none { println(0); } }
        }
        ok(text) { println(text); }
    }
}
PROGRAM
positive tagged-values "$suite/tagged-values.hlo" 'sample
sample
42
-1
-1
9
'

negative parse-int-match-exhaustiveness 'func main() { match parse_int("1") { some(value) { println(value); } } }' 1:15 \
    'match requires both some and none cases' \
    'func main() { match parse_int("1") { some(value) { println(value); } } }' '              ^^^^^'

cat > "$suite/tagged-memory.hlo" <<'PROGRAM'
func read_twice(wrapped: result[view[int], int]) -> int {
    val first = match wrapped {
        ok(part) { part[0]; }
        err(code) { code; }
    };
    match wrapped {
        ok(part) { return first + part[0]; }
        err(code) { return code; }
    }
}

func unwrap(wrapped: option[owned[int]], absent: int) -> int {
    match wrapped {
        some(handle) { handle[0]; }
        none { absent; }
    };
}

func main() {
    arena storage {
        val handle = alloc(storage, 2, 7);
        val original_view = slice(handle, 0, 2);
        val wrapped = tag option[owned[int]].some(handle);
        val owned_again = match wrapped {
            some(payload) { payload; }
            none { alloc(storage, 1, 0); }
        };
        println(unwrap(tag option[owned[int]].some(owned_again), -1));
        println(unwrap(tag option[owned[int]].none(), -1));
        var borrowed = tag result[view[int], int].err(0);
        {
            val copy = tag result[view[int], int].ok(original_view);
            borrowed = copy;
        }
        println(read_twice(borrowed));
        println(read_twice(borrowed));
    }
}
PROGRAM
positive tagged-memory "$suite/tagged-memory.hlo" '7
-1
14
14
'

# Each cookbook recipe pairs a standalone Helio program with exact stdout.
for chapter in "$root"/doc/cookbook/[0-9][0-9]-*.md; do
    chapter_name=${chapter##*/}
    if ! awk -v prefix="$suite/cookbook-${chapter_name%.md}" '
        state == "source" {
            if ($0 == "```") {
                close(source)
                state = "expect"
            } else {
                print > source
            }
            next
        }
        state == "expect" {
            if ($0 ~ /^[[:space:]]*$/) next
            if ($0 != "```text") exit 1
            printf "%s", "" > stdout
            state = "stdout"
            next
        }
        state == "stdout" {
            if ($0 == "```") {
                close(stdout)
                state = ""
            } else {
                print > stdout
            }
            next
        }
        $0 == "```helio" {
            recipe = prefix "-" ++count
            source = recipe ".hlo"
            stdout = recipe ".stdout"
            printf "%s", "" > source
            state = "source"
        }
        END { if (state != "") exit 1 }
    ' "$chapter"; then
        fail "$chapter_name has an incomplete helio/text recipe pair"
    fi
done
set -- "$suite"/cookbook-*.hlo
[ -f "$1" ] || fail "no cookbook recipes found"
for recipe do
    label=${recipe##*/}
    # The sentinel preserves trailing newlines across command substitution.
    expected=$(cat "${recipe%.hlo}.stdout" && printf '.')
    positive "${label%.hlo}" "$recipe" "${expected%.}"
done

cat > "$suite/integer-math.hlo" <<'PROGRAM'
// The module is loaded through the standard frontend.
import math;
func main() {
    val minimum = -9223372036854775808;
    println(abs_int(-7));
    println(min_int(-4, 7));
    println(max_int(-4, 7));
    println(clamp_int(-2, 0, 9));
    println(clamp_int(5, 0, 9));
    println(gcd(0, 0));
    println(gcd(minimum, -1));
    println(gcd(12, minimum));
    println(lcm(0, minimum));
    println(lcm(-21, 6));
    println(lcm(3037000500, 3037000500));
    println(isqrt(0));
    println(isqrt(1));
    println(isqrt(9223372030926249000));
    println(isqrt(9223372030926249001));
    println(isqrt(9223372036854775807));
}
PROGRAM
positive integer-math "$suite/integer-math.hlo" '7
-4
7
0
5
0
1
4
0
42
3037000500
0
1
3037000498
3037000499
3037000499
'

cat > "$suite/float-math.hlo" <<'PROGRAM'
import math;
func main() {
    val nan = sqrt(-1.0);
    val infinity = pow(2.0, 1024.0);
    val zero = -0.0;
    val clamped_nan = clamp_float(nan, 0.0, 1.0);
    println(nan != nan && sin(infinity) != sin(infinity));
    println(floor(nan) != floor(nan) && clamped_nan != clamped_nan);
    println(infinity > 1.7976931348623157e308 && sqrt(infinity) == infinity);
    println(floor(-infinity) == -infinity && ceil(infinity) == infinity);
    println(round(-2.5) == -3.0 && round(2.5) == 3.0);
    println(floor(-2.25) == -3.0 && ceil(-2.25) == -2.0);
    println(pow(sqrt(zero), -3.0) == -infinity && pow(sin(zero), -3.0) == -infinity);
    println(pow(ceil(-0.25), -3.0) == -infinity && pow(round(-0.25), -3.0) == -infinity);
    println(pow(fabs(zero), -3.0) == infinity && fabs(-infinity) == infinity && fabs(nan) != nan);
    println(pow(clamp_float(zero, 0.0, 1.0), -3.0) == -infinity);
    println(clamp_float(infinity, -1.0, 1.0) == 1.0 && clamp_float(-infinity, -1.0, 1.0) == -1.0);
    println(E == 2.718281828459045 && PI == 3.141592653589793);
    println(cos(0.0) == 1.0 && pow(nan, 0.0) == 1.0);
}
PROGRAM
positive float-math "$suite/float-math.hlo" 'true
true
true
true
true
true
true
true
true
true
true
true
true
'

cat > "$suite/no-math-import.hlo" <<'PROGRAM'
func sqrt(x: int) -> int { x; }
func isqrt() -> int { 6; }
func main() { val PI = 3; println(sqrt(PI) + isqrt()); }
PROGRAM
positive math-names-opt-in "$suite/no-math-import.hlo" '9
'

if [ "${HELIO_BOOTSTRAP_SEED:-0}" != 1 ]; then
mkdir -p "$suite/modules/nested"
cat > "$suite/modules/nested/number.hlo" <<'PROGRAM'
pub func twice(value: int) -> int { value * 2; }
PROGRAM
cat > "$suite/modules/util.hlo" <<'PROGRAM'
import "./nested/number.hlo";
pub struct Pair { value: int }
pub func make(value: int) -> Pair { Pair { value: number.twice(value) }; }
PROGRAM
cat > "$suite/modules/main.hlo" <<'PROGRAM'
import "./util.hlo";
import math;
func main() { val pair = util.make(3); println(pair.value + isqrt(9)); }
PROGRAM
positive local-modules "$suite/modules/main.hlo" '9
'
cat > "$suite/modules/generic.hlo" <<'PROGRAM'
pub struct Box[T] { value: T; }
pub func lift[T](value: T) -> Box[T] { Box[T] { value: value }; }
PROGRAM
cat > "$suite/modules/generic-main.hlo" <<'PROGRAM'
import "./generic.hlo";
func get(box: generic.Box[int]) -> int { box.value; }
func main() {
    val number = generic.Box[int] { value: 5 };
    println(get(number));
    println(generic.lift[string]("hi").value);
}
PROGRAM
positive generic-modules "$suite/modules/generic-main.hlo" '5
hi
'
cat > "$suite/modules/generic_private.hlo" <<'PROGRAM'
struct Secret[T] { value: T; }
PROGRAM
cat > "$suite/modules/generic_private_main.hlo" <<'PROGRAM'
import "./generic_private.hlo";
func main() { val value = generic_private.Secret[int] { value: 1 }; }
PROGRAM
status_is 1 env CC="$suite/forbidden-cc" "$compiler" build "$suite/modules/generic_private_main.hlo" -o "$suite/private-output"
grep -F "private member 'Secret'" "$suite/stderr" >/dev/null || fail "generic-private-access diagnostic"
[ ! -e "$suite/cc-invoked" ] || fail "generic-private-access reached native compilation"
pass generic-private-access
cat > "$suite/modules/private.hlo" <<'PROGRAM'
func hidden() -> int { 1; }
PROGRAM
cat > "$suite/modules/private-main.hlo" <<'PROGRAM'
import "./private.hlo";
func main() { private.hidden(); }
PROGRAM
status_is 1 env CC="$suite/forbidden-cc" "$compiler" build "$suite/modules/private-main.hlo" -o "$suite/private-output"
grep -F "private member 'hidden'" "$suite/stderr" >/dev/null || fail "module-private-access diagnostic"
[ ! -e "$suite/cc-invoked" ] || fail "module-private-access reached native compilation"
pass module-private-access
fi

negative unknown-module 'import extra; func main() {}' 1:8 \
    "unknown module 'extra'" 'import extra; func main() {}' '       ^^^^^'
negative duplicate-math-import 'import math; import math; func main() {}' 1:21 \
    'duplicate math import' 'import math; import math; func main() {}' '                    ^^^^'
negative math-needs-import 'func main() { println(sqrt(4.0)); }' 1:23 \
    "undefined function 'sqrt'" 'func main() { println(sqrt(4.0)); }' '                      ^^^^'
negative math-native-collision 'import math; func sqrt() {} func main() {}' 1:19 \
    'duplicate or reserved function name' 'import math; func sqrt() {} func main() {}' '                  ^^^^'
negative math-helio-collision 'import math; func gcd() {} func main() {}' 1:19 \
    'duplicate or reserved function name' 'import math; func gcd() {} func main() {}' '                  ^^^'
negative math-private-trap 'import math; func main() { negative_isqrt(); }' 1:28 \
    "undefined function 'negative_isqrt'" 'import math; func main() { negative_isqrt(); }' '                           ^^^^^^^^^^^^^^'
negative math-wrong-type 'import math; func main() { sqrt(4); }' 1:33 \
    'type mismatch: expected float, got int' 'import math; func main() { sqrt(4); }' '                                ^'

cat > "$suite/isqrt-negative.hlo" <<'PROGRAM'
import math;
func main() { println(isqrt(arg_count() - 1)); }
PROGRAM
cat > "$suite/expected" <<DIAGNOSTIC
$root/stdlib/math.hlo:37:16: error: isqrt requires a nonnegative integer
    if n < 0 { negative_isqrt(); }
               ^^^^^^^^^^^^^^
DIAGNOSTIC
status_is 1 "$compiler" run "$suite/isqrt-negative.hlo"
[ ! -s "$suite/stdout" ] && cmp -s "$suite/expected" "$suite/stderr" ||
    fail "negative isqrt diagnostic differs from oracle"
if [ -n "$artifacts" ]; then
    sed '1s|^.*/stdlib/math\.hlo:|stdlib/math.hlo:|' "$suite/stderr" > "$artifacts/isqrt-negative.raw"
fi
pass isqrt-negative

cat > "$suite/owned-write.hlo" <<'PROGRAM'
struct Sample { items: [float; 2] }
func main() {
    arena scratch {
        val source = alloc(scratch, 1000, Sample { items: [1.5, 2.0] });
        val view = slice(source, 998, 1000);
        var moved = source;
        moved[999].items[1] += 7.25;
        moved[998] = Sample { items: [3.0, 4.0] };
        println(view[0].items[0]);
        println(view[1].items[1]);
    }
}
PROGRAM
positive owned-write "$suite/owned-write.hlo" '3
9.25
'
negative owned-val-write 'func main() { arena a { val x = alloc(a, 1, 0); x[0] = 1; } }' 1:54 \
    'cannot assign through a val binding' 'func main() { arena a { val x = alloc(a, 1, 0); x[0] = 1; } }' '                                                     ^'

cat > "$suite/expression.hlo" <<'PROGRAM'
func twice(x: int) -> int { x * 2; }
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
    { val x = if false { 6; } else if true { 7; } else { 8; }; println(x); }
    println(x);
    37;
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

cat > "$suite/interpolation.hlo" <<'PROGRAM'
struct Point { x: int }
func format_point(p: Point) -> string { "Point(${p.x})"; }
func main() {
    val name = "Helio";
    val count = -9223372036854775808;
    println("hi $name: $count, ${1.25}, ${!false}");
    println("\$name \${1} $5 \\$name");
    println("héllo ${"inner ${"}"}"} ${""}end");
    println("a${"\0"}b" == "a\0b");
    println("${if true { // brace in comment: }
        format_point(Point { x: 7 });
    } else { ""; }}");
    var x = 0;
    println("$x${x += 1}${x += 1}$x");
}
PROGRAM
positive interpolation "$suite/interpolation.hlo" 'hi Helio: -9223372036854775808, 1.25, true
$name ${1} $5 \Helio
héllo inner } end
true
Point(7)
0122
'

cat > "$suite/interpolation-lifetime.hlo" <<'PROGRAM'
struct Message { text: string }
func build_message(use_early: bool) -> Message {
    val local = "value";
    Message { text: "$local=${if use_early { return Message { text: "early" }; } else { 42; }}" };
}
func main() {
    var outside = "";
    {
        val inside = build_message(false);
        outside = "(${inside.text})";
    }
    println(outside);
    println(build_message(true).text);
    for i in 0..4 {
        println("$i:${if i < 2 { continue; } else if i == 3 { break; } else { i; }}");
    }
}
PROGRAM
positive interpolation-lifetime "$suite/interpolation-lifetime.hlo" '(value=42)
early
2:2
'

cat > "$suite/named-defaults.hlo" <<'PROGRAM'
func greet(name: string = "world", count: int = (2 + 1) * 3) -> string { "$name:$count"; }
func number(a: int, b: int = 2, c: int) -> int { a * 100 + b * 10 + c; }
func countdown(n: int, step: int = 1) -> int {
    if n <= 0 { 0; } else { 1 + countdown(n: n - step); };
}
func main() {
    println(greet());
    println(greet(count: 1));
    println(greet("hello", count: 2));
    println(number(c: 3, a: 1));
    println(number(5, 6, c: 7,));
    var x = 0;
    println(number(c: x += 1, a: x += 1, b: x += 1));
    println(number(c: number(a: 0, c: 1), a: 2));
    println(countdown(step: 2, n: 4));
    println(later(suffix: "!"));
    println(later());
}
func later(prefix: string = "n=${2 * 3}", suffix: string = "?") -> string { "$prefix$suffix"; }
PROGRAM
positive named-defaults "$suite/named-defaults.hlo" 'world:9
world:1
hello:2
123
567
231
241
3
n=6!
n=6?
'

cat > "$suite/default-constants.hlo" <<'PROGRAM'
struct Pair { numbers: [int; 2], label: string }
func with_pair(p: Pair = Pair { numbers: [4, 7], label: "x" }, f: float = - -1.25) -> string {
    "${p.label}:${p.numbers[1]}:$f";
}
func with_index(n: int = [3, 8][1], flag: bool = if 2 > 1 { !false && true; } else { [false][2]; }) -> string {
    "$n/$flag";
}
func lazy(n: int = 1 / 0) -> int { n; }
func main() {
    println(with_pair());
    println(with_index());
    println(lazy(5));
}
PROGRAM
positive default-constants "$suite/default-constants.hlo" 'x:7:1.25
8/true
5
'

cat > "$suite/control.hlo" <<'PROGRAM'
func choose(x: bool) -> int {
    if x { return 9; } else { 6; };
}
func early(x: bool) -> int {
    if x { return 4; } else { return 5; };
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
    "dead tail";
}
func discard(flag: bool) {
    if flag { println(4); 9; } else { println(5); false; };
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
func pack(left: int, right: int) -> int { left * 10 + right; }
func main() {
    var x = 2;
    println(pack(x, x = 5));
    var hits = 0;
    for i in 0..4 {
        for if i < 2 { continue; } else { false; } {}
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
func copy(input: Bucket) -> Bucket { input; }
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
    println([if true { 9; } else { 4; }][0]);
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

cat > "$suite/standard-streams.hlo" <<'PROGRAM'
func main() {
    for true {
        match read_line() {
            some(line) {
                println(line);
                eprint("stderr: ");
                eprintln(line);
            }
            none { break; }
        }
    }
}
PROGRAM
printf 'first\000line\n\nlast' > "$suite/standard-input"
printf 'first\000line\n\nlast\n' > "$suite/expected-stdout"
printf 'stderr: first\000line\nstderr: \nstderr: last\n' > "$suite/expected-stderr"
status_is 0 "$compiler" build "$suite/standard-streams.hlo" -o "$suite/standard-streams"
status_is 0 sh -c '"$1" < "$2"' sh "$suite/standard-streams" "$suite/standard-input"
cmp -s "$suite/expected-stdout" "$suite/stdout" && cmp -s "$suite/expected-stderr" "$suite/stderr" ||
    fail "standard streams native output"
status_is 0 "$compiler" emit-c "$suite/standard-streams.hlo"
[ ! -s "$suite/stderr" ] || fail "standard streams emit-c stderr"
cp "$suite/stdout" "$suite/standard-streams.c"
grep -q 'h_read_line_in(h_iteration_' "$suite/standard-streams.c" || fail "stdin iteration storage"
status_is 0 "$cc" -std=c99 -Wall -Wextra -Werror -pedantic -I"$root/runtime" \
    "$suite/standard-streams.c" -o "$suite/standard-streams-c" -lm
status_is 0 sh -c '"$1" < "$2"' sh "$suite/standard-streams-c" "$suite/standard-input"
cmp -s "$suite/expected-stdout" "$suite/stdout" && cmp -s "$suite/expected-stderr" "$suite/stderr" ||
    fail "standard streams emitted C output"
pass standard-input-output-and-error

cat > "$suite/streaming-files.hlo" <<'PROGRAM'
func main() {
    val input = file_open_read(arg_at(0));
    val output = file_open_write(arg_at(1));
    for true {
        match file_read_line(input) {
            some(line) {
                file_write(output, line);
                file_write(output, "\n");
            }
            none { break; }
        }
    }
    file_close(input);
    file_close(output);
    val appended = file_open_append(arg_at(1));
    file_write(appended, "tail\0");
    file_close(appended);
}
PROGRAM
printf 'first\000line\n\nlast' > "$suite/stream-input"
printf 'old contents that must be truncated' > "$suite/stream-output"
printf 'first\000line\n\nlast\ntail\000' > "$suite/expected-stream-output"
status_is 0 "$compiler" build "$suite/streaming-files.hlo" -o "$suite/streaming-files"
status_is 0 "$suite/streaming-files" "$suite/stream-input" "$suite/stream-output"
cmp -s "$suite/expected-stream-output" "$suite/stream-output" && [ ! -s "$suite/stderr" ] ||
    fail "streaming files native output"
printf 'old contents that must be truncated' > "$suite/stream-output-c"
status_is 0 "$compiler" emit-c "$suite/streaming-files.hlo"
[ ! -s "$suite/stderr" ] || fail "streaming files emit-c stderr"
cp "$suite/stdout" "$suite/streaming-files.c"
grep -q 'h_file_read_line_in(h_iteration_' "$suite/streaming-files.c" || fail "file iteration storage"
status_is 0 "$cc" -std=c99 -Wall -Wextra -Werror -pedantic -I"$root/runtime" \
    "$suite/streaming-files.c" -o "$suite/streaming-files-c" -lm
status_is 0 "$suite/streaming-files-c" "$suite/stream-input" "$suite/stream-output-c"
cmp -s "$suite/expected-stream-output" "$suite/stream-output-c" && [ ! -s "$suite/stderr" ] ||
    fail "streaming files emitted C output"
pass streaming-files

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
negative read-line-arity 'func main() { read_line(1); }' 1:15 \
    'wrong argument count' 'func main() { read_line(1); }' '              ^^^^^^^^^'
negative file-write-type 'func main() { file_write("not-a-file", "text"); }' 1:26 \
    'type mismatch: expected int, got string' 'func main() { file_write("not-a-file", "text"); }' '                         ^^^^^^^^^^^^'
negative error-print-aggregate 'func main() { eprintln([1]); }' 1:24 \
    'print expects a primitive value' 'func main() { eprintln([1]); }' '                       ^'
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
negative if-expression-missing-else 'func main() { val n = if true { 1; }; }' 1:23 \
    'if expression requires an else branch' 'func main() { val n = if true { 1; }; }' '                      ^^'
negative if-chain-missing-else 'func main() { val n = if true { 1; } else if false { 2; }; }' 1:43 \
    'if expression requires an else branch' 'func main() { val n = if true { 1; } else if false { 2; }; }' '                                          ^^'
negative if-expression-branch-type 'func main() { val n = if true { 1; } else { "one"; }; }' 1:43 \
    'type mismatch: expected int, got string' 'func main() { val n = if true { 1; } else { "one"; }; }' '                                          ^'
negative if-expression-void-branch 'func main() { val n = if true { 1; } else { println(0); }; }' 1:43 \
    'type mismatch: expected int, got void' 'func main() { val n = if true { 1; } else { println(0); }; }' '                                          ^'
negative missing-return 'func main() -> int {}' 1:6 \
    'missing return value' 'func main() -> int {}' '     ^^^^'
negative partial-return 'func main() -> int { if true { return 1; } }' 1:6 \
    'missing return value' 'func main() -> int { if true { return 1; } }' '     ^^^^'
negative loop-only-return 'func main() -> int { for true { return 1; } }' 1:6 \
    'missing return value' 'func main() -> int { for true { return 1; } }' '     ^^^^'
negative wrong-return-type 'func main() -> int { return true; }' 1:22 \
    'type mismatch: expected int, got bool' 'func main() -> int { return true; }' '                     ^^^^^^'
negative wrong-tail-type 'func main() -> int { true; }' 1:22 \
    'type mismatch: expected int, got bool' 'func main() -> int { true; }' '                     ^^^^'
negative missing-final-expression-semicolon 'func main() -> int { 0 }' 1:24 \
    'expected ;' 'func main() -> int { 0 }' '                       ^'
negative missing-value-return-semicolon 'func main() -> int { return 0 }' 1:31 \
    'expected ;' 'func main() -> int { return 0 }' '                              ^'
negative missing-void-return-semicolon 'func main() { return }' 1:22 \
    'expected ;' 'func main() { return }' '                     ^'
negative missing-final-call-semicolon 'func main() { println(0) }' 1:26 \
    'expected ;' 'func main() { println(0) }' '                         ^'
negative missing-if-branch-semicolon 'func main() { val n = if true { 1 } else { 0; }; }' 1:35 \
    'expected ;' 'func main() { val n = if true { 1 } else { 0; }; }' '                                  ^'
negative missing-match-arm-semicolon 'func main() { val n = match (tag option[int].none()) { none { 0 } some(x) { x; } }; }' 1:65 \
    'expected ;' 'func main() { val n = match (tag option[int].none()) { none { 0 } some(x) { x; } }; }' '                                                                ^'
negative standalone-if-missing-return 'func main() -> int { if true { 1; } else { 0; } }' 1:6 \
    'missing return value' 'func main() -> int { if true { 1; } else { 0; } }' '     ^^^^'
negative bare-nonvoid-return 'func main() -> int { return; }' 1:22 \
    'type mismatch: expected int, got void' 'func main() -> int { return; }' '                     ^^^^^^'
negative unreachable-statement 'func main() { return; println(dead); }' 1:31 \
    "undefined binding 'dead'" 'func main() { return; println(dead); }' '                              ^^^^'
negative unreachable-tail 'func main() -> int { return 1; dead; }' 1:32 \
    "undefined binding 'dead'" 'func main() -> int { return 1; dead; }' '                               ^^^^'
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
negative break-in-own-loop-condition 'func main() { for if true { break; } else { false; } {} }' 1:29 \
    'break outside a loop' 'func main() { for if true { break; } else { false; } {} }' '                            ^^^^^'
negative invalid-entry-signature 'func main(x: int) {}' 1:6 \
    'main must take no parameters and return int or void' 'func main(x: int) {}' '     ^^^^'
negative recursive-type 'struct A { a: A } func main() {}' 1:8 \
    'recursive value type' 'struct A { a: A } func main() {}' '       ^'
negative lexer 'func main() { @ }' 1:15 \
    'unexpected character' 'func main() { @ }' '              ^'
negative unterminated 'func main() { println("hi); }' 1:23 \
    'unterminated string' 'func main() { println("hi); }' '                      ^'
negative unterminated-block-comment 'func main() {
  /* missing closing delimiter
}' 2:3 \
    'unterminated block comment' '  /* missing closing delimiter' '  ^^'
negative overlapping-block-comment '/*/' 1:1 \
    'unterminated block comment' '/*/' '^^'
negative block-comment-crlf-span "$(printf 'func main() {\r\n  /* first\r\n  */ @\r\n}')" 3:6 \
    'unexpected character' '  */ @' '     ^'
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

negative interpolation-unknown 'func main() { println("hello $missing"); }' 1:31 \
    "undefined binding 'missing'" 'func main() { println("hello $missing"); }' '                              ^^^^^^^'
negative interpolation-scope 'func main() { { val local = 1; } println("$local"); }' 1:44 \
    "undefined binding 'local'" 'func main() { { val local = 1; } println("$local"); }' '                                           ^^^^^'
negative interpolation-array 'func main() { println("${[1, 2]}"); }' 1:26 \
    'interpolation requires int, float, bool, or string' 'func main() { println("${[1, 2]}"); }' '                         ^'
negative interpolation-struct 'struct S { x: int } func main() { val s = S { x: 1 }; println("$s"); }' 1:65 \
    'interpolation requires int, float, bool, or string' 'struct S { x: int } func main() { val s = S { x: 1 }; println("$s"); }' '                                                                ^'
negative interpolation-void 'func main() { println("${println(1)}"); }' 1:26 \
    'interpolation requires int, float, bool, or string' 'func main() { println("${println(1)}"); }' '                         ^^^^^^^'
negative interpolation-empty 'func main() { println("${}"); }' 1:26 \
    'expected expression' 'func main() { println("${}"); }' '                         ^'
negative interpolation-missing-close 'func main() { println("${1); }' 1:27 \
    'expected }' 'func main() { println("${1); }' '                          ^'
negative interpolation-invalid-escape 'func main() { println("${1}\q"); }' 1:28 \
    'invalid string escape' 'func main() { println("${1}\q"); }' '                           ^^'
negative unknown-named-argument 'func f(x: int) {} func main() { f(y: 1); }' 1:35 \
    "unknown parameter 'y'" 'func f(x: int) {} func main() { f(y: 1); }' '                                  ^'
negative duplicate-named-argument 'func f(x: int) {} func main() { f(x: 1, x: 2); }' 1:41 \
    "duplicate argument for parameter 'x'" 'func f(x: int) {} func main() { f(x: 1, x: 2); }' '                                        ^'
negative duplicate-positional-and-named 'func f(x: int) {} func main() { f(1, x: 2); }' 1:38 \
    "duplicate argument for parameter 'x'" 'func f(x: int) {} func main() { f(1, x: 2); }' '                                     ^'
negative positional-after-named 'func f(x: int, y: int) {} func main() { f(y: 1, 2); }' 1:49 \
    'positional argument after named argument' 'func f(x: int, y: int) {} func main() { f(y: 1, 2); }' '                                                ^'
negative missing-required-argument 'func f(x: int, y: int = 1) {} func main() { f(y: 2); }' 1:45 \
    "missing required argument 'x'" 'func f(x: int, y: int = 1) {} func main() { f(y: 2); }' '                                            ^'
negative missing-required-after-default 'func f(x: int = 1, y: int) {} func main() { f(); }' 1:45 \
    "missing required argument 'y'" 'func f(x: int = 1, y: int) {} func main() { f(); }' '                                            ^'
negative wrong-named-argument-type 'func f(x: int) {} func main() { f(x: true); }' 1:38 \
    'type mismatch: expected int, got bool' 'func f(x: int) {} func main() { f(x: true); }' '                                     ^^^^'
negative wrong-unused-default-type 'func f(x: int = true) {} func main() {}' 1:17 \
    'type mismatch: expected int, got bool' 'func f(x: int = true) {} func main() {}' '                ^^^^'
negative default-call 'func f(x: int = arg_count()) {} func main() { f(1); }' 1:17 \
    'default value must be a constant expression' 'func f(x: int = arg_count()) {} func main() { f(1); }' '                ^^^^^^^^^'
negative default-parameter-capture 'func f(x: int, y: int = x) {} func main() { f(2, 3); }' 1:25 \
    'default value must be a constant expression' 'func f(x: int, y: int = x) {} func main() { f(2, 3); }' '                        ^'
negative default-interpolation-capture 'func f(s: string = "$local") {} func main() { val local = "x"; f(); }' 1:22 \
    'default value must be a constant expression' 'func f(s: string = "$local") {} func main() { val local = "x"; f(); }' '                     ^^^^^'
negative default-branch-statement 'func f(x: int = if true { 1; } else { return 2; }) {} func main() {}' 1:39 \
    'default value must be a constant expression' 'func f(x: int = if true { 1; } else { return 2; }) {} func main() {}' '                                      ^^^^^^'
negative default-assignment 'func f(x: int = (0 = 1)) {} func main() {}' 1:20 \
    'default value must be a constant expression' 'func f(x: int = (0 = 1)) {} func main() {}' '                   ^'

negative arena-view-escape 'func main() { arena a { var out = slice(alloc(a, 1, 0), 0, 1); arena b { out = slice(alloc(b, 1, 1), 0, 1); } } }' 1:80 \
    'scoped value would escape its arena' 'func main() { arena a { var out = slice(alloc(a, 1, 0), 0, 1); arena b { out = slice(alloc(b, 1, 1), 0, 1); } } }' '                                                                               ^^^^^'
negative arena-owned-escape 'func main() { arena a { var out = alloc(a, 1, 0); arena b { out = alloc(b, 1, 1); } } }' 1:67 \
    'scoped value would escape its arena' 'func main() { arena a { var out = alloc(a, 1, 0); arena b { out = alloc(b, 1, 1); } } }' '                                                                  ^^^^^'
negative arena-branch-escape 'func main() { arena a { var out = slice(alloc(a, 1, 0), 0, 1); arena b { out = if true { out; } else { slice(alloc(b, 1, 1), 0, 1); }; } } }' 1:80 \
    'scoped value would escape its arena' 'func main() { arena a { var out = slice(alloc(a, 1, 0), 0, 1); arena b { out = if true { out; } else { slice(alloc(b, 1, 1), 0, 1); }; } } }' '                                                                               ^^'
negative arena-return-expression 'func f() -> int { arena a { return alloc(a, 1, 0); } } func main() {}' 1:36 \
    'scoped value would escape its arena' 'func f() -> int { arena a { return alloc(a, 1, 0); } } func main() {}' '                                   ^^^^^'
negative arena-return-signature 'func leak(items: view[int]) -> view[int] { items; } func main() {}' 1:6 \
    'cannot return a scoped value' 'func leak(items: view[int]) -> view[int] { items; } func main() {}' '     ^^^^'
negative arena-capability 'func main() { arena a { val copy = a; } }' 1:36 \
    'arena name can only be used by alloc' 'func main() { arena a { val copy = a; } }' '                                   ^'
negative view-field 'struct S { items: view[int] } func main() {}' 1:12 \
    'field cannot be a scoped value' 'struct S { items: view[int] } func main() {}' '           ^^^^^'
negative owned-array-element 'func main() { arena a { val data = alloc(a, 1, 0); val list = [data]; } }' 1:64 \
    'array element cannot be a scoped value' 'func main() { arena a { val data = alloc(a, 1, 0); val list = [data]; } }' '                                                               ^^^^'
negative view-read-only 'func main() { arena a { var v = slice(alloc(a, 1, 0), 0, 1); v[0] = 4; } }' 1:67 \
    'expected an assignable binding, field, or element' 'func main() { arena a { var v = slice(alloc(a, 1, 0), 0, 1); v[0] = 4; } }' '                                                                  ^'
negative moved-binding 'func main() { arena a { val data = alloc(a, 1, 0); val other = data; println(data.len); } }' 1:78 \
    'use of moved owned handle '"'"'data'"'"'' 'func main() { arena a { val data = alloc(a, 1, 0); val other = data; println(data.len); } }' '                                                                             ^^^^'
negative moved-assignment 'func main() { arena a { val data = alloc(a, 1, 0); var other = alloc(a, 1, 1); other = data; println(data[0]); } }' 1:102 \
    'use of moved owned handle '"'"'data'"'"'' 'func main() { arena a { val data = alloc(a, 1, 0); var other = alloc(a, 1, 1); other = data; println(data[0]); } }' '                                                                                                     ^^^^'
negative moved-named 'func take(x: owned[int], y: owned[int]) {} func main() { arena a { val data = alloc(a, 1, 0); take(y: data, x: data); } }' 1:112 \
    'use of moved owned handle '"'"'data'"'"'' 'func take(x: owned[int], y: owned[int]) {} func main() { arena a { val data = alloc(a, 1, 0); take(y: data, x: data); } }' '                                                                                                               ^^^^'
negative moved-interpolation 'func take(x: owned[int]) -> int { x[0]; } func main() { arena a { val data = alloc(a, 1, 0); println("${take(data)} ${data.len}"); } }' 1:119 \
    'use of moved owned handle '"'"'data'"'"'' 'func take(x: owned[int]) -> int { x[0]; } func main() { arena a { val data = alloc(a, 1, 0); println("${take(data)} ${data.len}"); } }' '                                                                                                                      ^^^^'
negative view-interpolation 'func main() { arena a { val v = slice(alloc(a, 1, 0), 0, 1); println("$v"); } }' 1:72 \
    'interpolation requires int, float, bool, or string' 'func main() { arena a { val v = slice(alloc(a, 1, 0), 0, 1); println("$v"); } }' '                                                                       ^'
negative moved-branch 'func take(x: owned[int]) {} func main() { arena a { val data = alloc(a, 1, 0); if arg_count() == 0 { take(data); } println(data.len); } }' 1:124 \
    'use of moved owned handle '"'"'data'"'"'' 'func take(x: owned[int]) {} func main() { arena a { val data = alloc(a, 1, 0); if arg_count() == 0 { take(data); } println(data.len); } }' '                                                                                                                           ^^^^'
negative moved-short-circuit 'func take(x: owned[int]) -> bool { true; } func main() { arena a { val data = alloc(a, 1, 0); val b = arg_count() == 0 && take(data); println(data.len); } }' 1:143 \
    'use of moved owned handle '"'"'data'"'"'' 'func take(x: owned[int]) -> bool { true; } func main() { arena a { val data = alloc(a, 1, 0); val b = arg_count() == 0 && take(data); println(data.len); } }' '                                                                                                                                              ^^^^'
negative moved-loop 'func take(x: owned[int]) {} func main() { arena a { val data = alloc(a, 1, 0); for i in 0..2 { take(data); } } }' 1:101 \
    'cannot move an outer owned handle in a repeating loop' 'func take(x: owned[int]) {} func main() { arena a { val data = alloc(a, 1, 0); for i in 0..2 { take(data); } } }' '                                                                                                    ^^^^'
negative moved-loop-condition 'func take(x: owned[int]) -> bool { false; } func main() { arena a { val data = alloc(a, 1, 0); for take(data) {} } }' 1:105 \
    'cannot move an outer owned handle in a repeating loop' 'func take(x: owned[int]) -> bool { false; } func main() { arena a { val data = alloc(a, 1, 0); for take(data) {} } }' '                                                                                                        ^^^^'
negative owned-default 'func f(x: owned[int] = alloc(a, 1, 0)) {} func main() {}' 1:24 \
    'default value must be a constant expression' 'func f(x: owned[int] = alloc(a, 1, 0)) {} func main() {}' '                       ^^^^^'

cat > "$suite/arena-views.hlo" <<'PROGRAM'
struct Cell { values: [int; 2], weight: float, label: string }
func read(cells: view[Cell]) -> string {
    val cell = cells[0];
    "${cell.values[1]}:${cell.weight}:${cell.label}";
}
func main() {
    arena memory {
        val flag = alloc(memory, 1, true);
        val cells: owned[Cell] = alloc(memory, 3, Cell { values: [2, 7], weight: 1.5, label: "ready" });
        val first = slice(cells, 1, 3);
        val second = slice(first, 0, 1);
        val tail = slice(second, 1, 1);
        val empty = slice(alloc(memory, 0, 0), 0, 0);
        val large = alloc(memory, 2048, 11);
        println("${flag[0]} ${first.len} ${tail.len} ${empty.len} ${large[2047]}");
        println(read(second));
    }
}
PROGRAM
positive arena-views "$suite/arena-views.hlo" 'true 2 0 0 11
7:1.5:ready
'

positive arena-associated-returns "$examples/memory/arena-associated-returns.hlo" '14
'
positive arena-relocation "$examples/memory/arena-relocation.hlo" 'kept!
9
'
negative arena-relocation-source-use 'func main() { arena outer { arena inner { relocate(inner, outer); alloc(inner, 1, 0); } } }' 1:73 \
    "use of moved arena owner 'inner'" 'func main() { arena outer { arena inner { relocate(inner, outer); alloc(inner, 1, 0); } } }' '                                                                        ^^^^^'
negative arena-relocation-non-enclosing 'func main() { arena outer { arena middle { arena inner { relocate(inner, outer); } } } }' 1:58 \
    'relocation destination must be the enclosing arena' 'func main() { arena outer { arena middle { arena inner { relocate(inner, outer); } } } }' '                                                         ^^^^^^^^'
positive arena-associated-parameters "$examples/memory/arena-associated-parameters.hlo" '9
'
positive transitive-arena-allocation "$examples/memory/transitive-arena-allocation.hlo" '42
'
positive multiple-arena-capabilities "$examples/memory/multiple-arena-capabilities.hlo" '21
21
'
positive multiple-arena-aliases "$examples/memory/multiple-arena-aliases.hlo" '3
5
'

cat > "$suite/arena-teardown.hlo" <<'PROGRAM'
func read_before_return() -> int {
    arena first {
        arena second { return alloc(second, 2, 21)[1]; }
    }
}
func main() {
    arena keep {
        val data = alloc(keep, 1, 5);
        for n in 0..5 {
            arena per_iteration {
                arena nested {
                    val each = alloc(per_iteration, 1024, n);
                    if n == 0 { continue; }
                    if n == 3 { break; }
                    println(each[0] + data[0]);
                }
            }
        }
        println(read_before_return());
        println(data[0]);
    }
    arena clean { println(alloc(clean, 1, 42)[0]); }
}
PROGRAM
positive arena-teardown "$suite/arena-teardown.hlo" '6
7
21
5
42
'

cat > "$suite/owned-order.hlo" <<'PROGRAM'
func mark(value: int) -> int { println(value); value; }
func consume(first: owned[int], last: int, offset: int = 4) -> int { first[0] + last + offset; }
func main() {
    arena memory {
        val data = alloc(memory, 1, 7);
        val held = slice(data, 0, 1);
        var target = alloc(memory, 1, 0);
        target = data;
        println("order=${mark(1)},${consume(last: mark(2), first: target)},${held[0]}");
    }
}
PROGRAM
positive owned-order "$suite/owned-order.hlo" '1
2
order=1,13,7
'

negative fallible-non-tag 'func main() { val value = 1?; }' 1:28 \
    '? requires an option or result' \
    'func main() { val value = 1?; }' '                           ^'
negative fallible-incompatible-option 'func main() -> int { val value = tag option[int].none()?; value; }' 1:56 \
    '? cannot propagate option[int] from a function returning int' \
    'func main() -> int { val value = tag option[int].none()?; value; }' '                                                       ^'
negative fallible-incompatible-result 'func bad() -> result[int, int] { val value = tag result[int, string].err("x")?; tag result[int, int].ok(value); } func main() {}' 1:78 \
    '? cannot propagate result[int, string] from a function returning result[int, int]' \
    'func bad() -> result[int, int] { val value = tag result[int, string].err("x")?; tag result[int, int].ok(value); } func main() {}' '                                                                             ^'
negative fallible-fallback-type 'func main() { val value = tag option[int].none()? else return 1; }' 1:63 \
    'type mismatch: expected void, got int' \
    'func main() { val value = tag option[int].none()? else return 1; }' '                                                              ^'

negative match-missing 'func main() { match (tag option[int].none()) { some(n) { println(n); } } }' 1:15 \
    'match requires both some and none cases' \
    'func main() { match (tag option[int].none()) { some(n) { println(n); } } }' '              ^^^^^'
negative match-duplicate 'func main() { match (tag option[int].none()) { none {} none {} } }' 1:56 \
    'duplicate match case' \
    'func main() { match (tag option[int].none()) { none {} none {} } }' '                                                       ^^^^'
negative match-wrong-variant 'func main() { match (tag option[int].none()) { err(message) {} none {} } }' 1:48 \
    'invalid variant '"'"'err'"'"' for option[int]' \
    'func main() { match (tag option[int].none()) { err(message) {} none {} } }' '                                               ^^^'
negative match-missing-binding 'func main() { match (tag option[int].none()) { some {} none {} } }' 1:48 \
    'pattern requires a payload binding' \
    'func main() { match (tag option[int].none()) { some {} none {} } }' '                                               ^^^^'
negative match-unexpected-binding 'func main() { match (tag option[int].none()) { none(x) {} some(n) {} } }' 1:48 \
    'pattern does not accept a payload binding' \
    'func main() { match (tag option[int].none()) { none(x) {} some(n) {} } }' '                                               ^^^^'
negative match-wrong-type 'func main() { match 2 { none {} some(n) {} } }' 1:21 \
    'match requires an option or result' \
    'func main() { match 2 { none {} some(n) {} } }' '                    ^'
negative match-branch-type 'func main() { val value = match (tag result[int, string].ok(1)) { ok(n) { n; } err(e) { e; } }; }' 1:87 \
    'type mismatch: expected int, got string' \
    'func main() { val value = match (tag result[int, string].ok(1)) { ok(n) { n; } err(e) { e; } }; }' '                                                                                      ^'
negative tag-payload-type 'func main() { val value = tag result[int, bool].ok("wrong"); }' 1:52 \
    'type mismatch: expected int, got string' \
    'func main() { val value = tag result[int, bool].ok("wrong"); }' '                                                   ^^^^^^^'
negative tag-void-type 'func main() { val value = tag option[void].none(); }' 1:31 \
    'tagged payload cannot be void' \
    'func main() { val value = tag option[void].none(); }' '                              ^^^^^^'
negative tag-payload-count 'func main() { val value = tag option[int].some(); }' 1:43 \
    'variant requires a payload' \
    'func main() { val value = tag option[int].some(); }' '                                          ^^^^'
negative tag-absent-payload 'func main() { val value = tag option[int].none(2); }' 1:43 \
    'variant does not accept a payload' \
    'func main() { val value = tag option[int].none(2); }' '                                          ^^^^'
negative tag-owned-source-moved 'func main() { arena a { val data = alloc(a, 1, 0); val wrapped = tag option[owned[int]].some(data); println(data.len); } }' 1:109 \
    'use of moved owned handle '"'"'data'"'"'' \
    'func main() { arena a { val data = alloc(a, 1, 0); val wrapped = tag option[owned[int]].some(data); println(data.len); } }' '                                                                                                            ^^^^'
negative tag-match-moved-twice 'func main() { arena a { val wrapped = tag option[owned[int]].none(); match wrapped { some(x) {} none {} } match wrapped { none {} some(x) {} } } }' 1:113 \
    'use of moved tagged value '"'"'wrapped'"'"'' \
    'func main() { arena a { val wrapped = tag option[owned[int]].none(); match wrapped { some(x) {} none {} } match wrapped { none {} some(x) {} } } }' '                                                                                                                ^^^^^^^'
negative tag-match-payload-moved 'func main() { arena a { val wrapped = tag option[owned[int]].some(alloc(a, 1, 0)); match wrapped { some(x) { val copy = x; println(x.len); } none {} } } }' 1:132 \
    'use of moved owned handle '"'"'x'"'"'' \
    'func main() { arena a { val wrapped = tag option[owned[int]].some(alloc(a, 1, 0)); match wrapped { some(x) { val copy = x; println(x.len); } none {} } } }' '                                                                                                                                   ^'
negative tag-nested-moved 'func main() { arena a { val inside = tag option[owned[int]].none(); val box = tag result[int, option[owned[int]]].err(inside); val copy = inside; } }' 1:139 \
    'use of moved tagged value '"'"'inside'"'"'' \
    'func main() { arena a { val inside = tag option[owned[int]].none(); val box = tag result[int, option[owned[int]]].err(inside); val copy = inside; } }' '                                                                                                                                          ^^^^^^'
negative tag-view-escape 'func main() { var out = tag option[view[int]].none(); arena a { out = tag option[view[int]].some(slice(alloc(a, 1, 9), 0, 1)); } }' 1:93 \
    'scoped value would escape its arena' \
    'func main() { var out = tag option[view[int]].none(); arena a { out = tag option[view[int]].some(slice(alloc(a, 1, 9), 0, 1)); } }' '                                                                                            ^^^^'
negative tag-view-unwrapped-escape 'func main() { arena a { var out = slice(alloc(a, 1, 0), 0, 1); arena b { val v = tag option[view[int]].some(slice(alloc(b, 1, 9), 0, 1)); out = match v { some(part) { part; } none { out; } }; } } }' 1:145 \
    'scoped value would escape its arena' \
    'func main() { arena a { var out = slice(alloc(a, 1, 0), 0, 1); arena b { val v = tag option[view[int]].some(slice(alloc(b, 1, 9), 0, 1)); out = match v { some(part) { part; } none { out; } }; } } }' '                                                                                                                                                ^^^^^'
negative tag-view-return 'func leak(v: view[int]) -> result[int, option[view[int]]] { tag result[int, option[view[int]]].err(tag option[view[int]].some(v)); } func main() {}' 1:6 \
    'cannot return a scoped value' \
    'func leak(v: view[int]) -> result[int, option[view[int]]] { tag result[int, option[view[int]]].err(tag option[view[int]].some(v)); } func main() {}' '     ^^^^'
negative tag-owned-field 'struct Box { items: option[owned[int]] } func main() {}' 1:14 \
    'field cannot be a scoped value' \
    'struct Box { items: option[owned[int]] } func main() {}' '             ^^^^^'
negative tag-recursive-value 'struct Chain { next: option[Chain] } func main() {}' 1:22 \
    'recursive value type' \
    'struct Chain { next: option[Chain] } func main() {}' '                     ^^^^^^'

cat > "$suite/owned-branches.hlo" <<'PROGRAM'
func consume(data: owned[int]) -> int { data[0]; }
func branch(flag: bool) -> int {
    arena memory {
        val data = alloc(memory, 1, 9);
        val joined = if flag { data; } else { data; };
        if flag { return consume(joined); }
        return joined[0] + 1;
    }
}
func main() {
    println(branch(true));
    println(branch(false));
    for n in 0..2 {
        arena per_iteration { println(consume(alloc(per_iteration, 1, n))); }
    }
}
PROGRAM
positive owned-branches "$suite/owned-branches.hlo" '9
10
0
1
'

cat > "$suite/arena-exit.hlo" <<'PROGRAM'
func main() { arena first { arena second { val a = alloc(second, 5000, 0); exit_code(7); } } }
PROGRAM
positive arena-process-exit "$suite/arena-exit.hlo" '' 7

cat > "$suite/arena-runtime.c" <<'PROGRAM'
#include "helio_rt.h"
#include <assert.h>

int main(int argc, char **argv) {
    h_start(argc, argv);
    HArena *outer = h_arena_init();
    unsigned char *byte = h_arena_alloc(outer, 1, 1);
    *byte = 42;
    double *aligned = h_arena_alloc(outer, sizeof(*aligned), sizeof(*aligned));
    *aligned = 2.5;
    HArena *inner = h_arena_init();
    int initial = 10;
    HView items = h_arena_fill(inner, 2000, &initial, sizeof(initial), "bad allocation");
    HView tail = h_view_slice(items, 1999, 2000, "bad slice");
    int last;
    h_view_read(tail, 0, &last, "bad index");
    assert(last == 10);
    h_arena_reset(inner);
    assert(inner->chunks == NULL);
    int *reused = h_arena_alloc(inner, sizeof(*reused), sizeof(*reused));
    *reused = 17;
    assert(*reused == 17);
    HArena *newest = h_arena_init();
    h_arena_destroy(inner);
    assert(newest->outer == outer && outer->newer == newest);
    assert(*byte == 42 && *aligned == 2.5);
    h_arena_destroy(outer);
    assert(newest->outer == NULL && h_arenas == newest);
    h_arena_destroy(newest);
    assert(h_arenas == NULL);
}
PROGRAM
status_is 0 "$cc" -std=c99 -Wall -Wextra -Werror -pedantic -I"$root/runtime" \
    "$suite/arena-runtime.c" -o "$suite/arena-runtime" -lm
status_is 0 "$suite/arena-runtime"
[ ! -s "$suite/stdout" ] && [ ! -s "$suite/stderr" ] || fail "C arena runtime produced output"
pass arena-runtime-reset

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

positive local-collections "$examples/memory/local-collections.hlo" 'answer
42
'
[ "$(grep -c 'h_arena_init()' "$suite/emitted.c")" -eq 1 ] &&
    [ "$(grep -c 'h_arena_destroy(h_function_text);' "$suite/emitted.c")" -eq 1 ] &&
    grep -q 'h_buffer_string_in(h_function_text,' "$suite/emitted.c" ||
    fail 'local text and collections must share one function arena'

cat > "$suite/automatic.hlo" <<'PROGRAM'
struct Row { cells: [int; 2] }
func mark(n: int) -> int { println(n); n; }
func read(v: view[Row]) -> int { v[0].cells[0]; }
func main() {
    arena destination {
        var empty = alloc(mark(0), mark(9));
        array_push(empty, 7);
        println(empty[0]);
        var rows = alloc(1, Row { cells: [2, 3] });
        val old = slice(rows, 0, 1);
        rows[0].cells[0] = 5;
        array_push(rows, Row { cells: [8, 9] });
        rows[0].cells[0] = 6;
        val moved = rows;
        println(read(old));
        println(moved[0].cells[0]);
        val b = buffer_with_capacity(mark(0));
        buffer_append(b, "hello");
        val other = buffer_new();
        buffer_append(other, buffer_string(b));
        println(buffer_string(other));
    }
}
PROGRAM
sed 's/alloc(/alloc(destination, /g;s/buffer_new()/buffer_new(destination)/g;s/buffer_with_capacity(/buffer_with_capacity(destination, /g' \
    "$suite/automatic.hlo" > "$suite/explicit.hlo"
for mode in explicit automatic; do
    positive "$mode-growth" "$suite/$mode.hlo" '0
9
7
5
6
0
hello
'
done
for helper in arena_fill buffer_new buffer_with_capacity; do
    grep -q "h_${helper}(h_function_text" "$suite/emitted.c" ||
        fail "automatic $helper used the enclosing lexical arena"
done

cat > "$suite/automatic-scope.hlo" <<'PROGRAM'
func main() {
    var data = alloc(0, 0);
    var text = buffer_new();
    arena scratch {
        data = alloc(2, 7);
        text = buffer_with_capacity(0);
        buffer_append(text, "ok");
    }
    println(data[1]);
    println(buffer_string(text));
}
PROGRAM
positive automatic-scope "$suite/automatic-scope.hlo" '7
ok
'
runtime_failure automatic-negative-count 'func main() { alloc(-1, 0); }' 1:15 \
    'invalid arena allocation count' '              ^^^^^'
for capacity in '-1' 'm, -1'; do
    echo "func main() { arena m { buffer_with_capacity($capacity); } }" > "$suite/capacity.hlo"
    status_is 1 "$compiler" run "$suite/capacity.hlo"
    printf '%s\n' 'invalid buffer capacity' > "$suite/expected"
    cmp -s "$suite/expected" "$suite/stderr" || fail 'negative buffer capacity trap'
done
pass negative-buffer-capacity
source='func main() { alloc(false, 0); }'
negative automatic-count "$source" 1:21 'type mismatch: expected int, got bool' "$source" '                    ^^^^^'
source='func main() { buffer_with_capacity("8"); }'
negative automatic-capacity "$source" 1:36 'type mismatch: expected int, got string' "$source" '                                   ^^^'
source='func main() { arena m { alloc(m, 3); } }'
negative incomplete-alloc "$source" 1:25 'expected three positional arguments' "$source" '                        ^^^^^'
source='func main() { arena m { buffer_with_capacity(m); } }'
negative incomplete-buffer "$source" 1:25 'wrong argument count' "$source" '                        ^^^^^^^^^^^^^^^^^^^^'
source='func main() { alloc(1, buffer_new()); }'
negative automatic-handle-element "$source" 1:24 'buffer element must be a value type' "$source" '                       ^^^^^^^^^^'
source='func main() { val b = buffer_new(); val c = b; buffer_len(b); }'
negative automatic-moved "$source" 1:59 "use of moved owned handle 'b'" "$source" '                                                          ^'
source='func bad(m: arena) -> owned[int] in m { alloc(1, 0); } func main() {}'
negative automatic-contract "$source" 1:41 "returned value is not valid for the declared arena 'm'" "$source" '                                        ^^^^^'
source='func main() { alloc(count: 3, initial: 0); }'
negative automatic-named "$source" 1:15 'expected three positional arguments' "$source" '              ^^^^^'

positive growable-arrays "$examples/memory/growable_arrays.hlo" 'size 3, capacity 4
30
12
2
'
cat > "$suite/array-growth.hlo" <<'PROGRAM'
struct Row { cells: [int; 2] }
func rows(a: arena) -> owned[Row] in a {
    var data = alloc(a, 0, Row { cells: [0, 0] });
    println(array_capacity(data));
    for i in 0..4097 { array_push(data, Row { cells: [i, i + 1] }); }
    data;
}
func main() {
    arena outer {
        var data = rows(outer);
        println(data[4000].cells[1]);
        val last = array_pop(data);
        println(last.cells[0]);
        println(array_capacity(data));
        arena inner {
            var x = alloc(inner, 1, 5);
            val old = slice(x, 0, 1);
            relocate(inner, outer);
            array_push(x, x[0] + 1);
            x[0] = 9;
            println(old[0]);
            val both = slice(x, 0, 2);
            println(array_pop(x));
            array_push(x, 8);
            println(both[1]);
            val moved = x;
            println(array_capacity(moved));
        }
        var words = alloc(outer, 0, "");
        array_push(words, "hello");
        println(array_pop(words));
    }
}
PROGRAM
positive array-growth "$suite/array-growth.hlo" '0
4001
4096
8192
5
6
8
2
hello
'
source='func main() { arena a { var x = alloc(a, 0, 0); array_push(x, true); } }'
negative array-element-type "$source" 1:63 'type mismatch: expected int, got bool' "$source" '                                                              ^^^^'
source='func main() { arena a { val x = alloc(a, 0, 0); array_pop(x); } }'
negative array-immutable "$source" 1:59 'array mutation requires a var binding' "$source" '                                                          ^'
source='func main() { arena a { var x = buffer_new(a); array_pop(x); } }'
negative array-opaque-buffer "$source" 1:58 'expected an owned typed array' "$source" '                                                         ^'
source='func main() { arena a { var x = alloc(a, 0, 0); val y = x; array_pop(x); } }'
negative array-moved "$source" 1:70 "use of moved owned handle 'x'" "$source" '                                                                     ^'
source='func main() { arena a { var x = alloc(a, 0, ""); array_push(x, "a" + "b"); } }'
negative array-temporary "$source" 1:68 'scoped value would escape its arena' "$source" '                                                                   ^'
runtime_failure array-empty 'func main() { arena a { var x = alloc(a, 0, 0); array_pop(x); } }' 1:49 \
    'cannot pop an empty array' '                                                ^^^^^^^^^'
runtime_failure array-after-pop 'func main() { arena a { var x = alloc(a, 1, 0); array_pop(x); println(x[0]); } }' 1:72 \
    'view index out of bounds' '                                                                       ^'
runtime_failure upper-bound 'func main() { println([1][1]); }' 1:26 \
    'array index out of bounds' '                         ^'
runtime_failure lower-bound 'func main() { println([1][-1]); }' 1:26 \
    'array index out of bounds' '                         ^'
runtime_failure overflow 'func main() { println(9223372036854775807 + 1); }' 1:43 \
    'integer overflow' '                                          ^'
runtime_failure divide-zero 'func main() { println(1 / 0); }' 1:25 \
    'integer division by zero or overflow' '                        ^'

runtime_failure nested-bound 'func mark() -> int { println(99); 0; } func main() { var a = [[1]]; a[1][mark()] = 3; }' 1:70 \
    'array index out of bounds' '                                                                     ^'
runtime_failure omitted-default-trap 'func f(x: int = 1 / 0) -> int { x; } func main() { println(f()); }' 1:19 \
    'integer division by zero or overflow' '                  ^'

runtime_failure owned-write-upper-bound 'func main() { arena a { var x = alloc(a, 1, 0); x[1] = if true { println(99); 1; } else { 0; }; } }' 1:50 \
    'owned index out of bounds' '                                                 ^'
runtime_failure view-upper-bound 'func main() { arena a { val v = slice(alloc(a, 2, 0), 0, 1); println(v[1]); } }' 1:71 \
    'view index out of bounds' '                                                                      ^'
runtime_failure view-lower-bound 'func main() { arena a { val v = slice(alloc(a, 2, 0), 0, 1); println(v[-1]); } }' 1:71 \
    'view index out of bounds' '                                                                      ^'
runtime_failure view-empty-index 'func main() { arena a { val v = slice(alloc(a, 0, 0), 0, 0); println(v[0]); } }' 1:71 \
    'view index out of bounds' '                                                                      ^'
runtime_failure view-reversed-slice 'func main() { arena a { slice(alloc(a, 2, 0), 2, 1); } }' 1:25 \
    'view slice out of bounds' '                        ^^^^^'
runtime_failure view-slice-upper-bound 'func main() { arena a { slice(alloc(a, 2, 0), 0, 3); } }' 1:25 \
    'view slice out of bounds' '                        ^^^^^'
runtime_failure arena-negative-size 'func main() { arena a { alloc(a, -1, 0); } }' 1:25 \
    'invalid arena allocation count' '                        ^^^^^'
runtime_failure arena-size-overflow 'func main() { arena a { alloc(a, 9223372036854775807, 0); } }' 1:25 \
    'invalid arena allocation count' '                        ^^^^^'

status_is 0 "$compiler" build "$examples/basics/hello_world.hlo" -o "$suite/run-output"
status_is 1 env CC="$suite/missing-cc" "$compiler" build "$examples/basics/hello_world.hlo" -o "$suite/run-output"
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
status_is 1 env CC="$suite/partial-cc" "$compiler" build "$examples/basics/hello_world.hlo" -o "$suite/run-output"
[ -z "$(find "$suite" -name 'helio.*' -print)" ] || fail "failed build leaked generated files"
status_is 0 "$suite/run-output"
[ "$(cat "$suite/stdout")" = 'Hello, Helio!' ] || fail "failed build replaced an existing output"
pass native-compiler-failure

mkdir "$suite/private-tmp"
status_is 0 env TMPDIR="$suite/private-tmp" "$compiler" run "$examples/basics/hello_world.hlo"
[ -z "$(find "$suite/private-tmp" -name "helio.*" -print)" ] || fail "temporary directory leaked after run"
status_is 1 env TMPDIR="$suite/private-tmp" CC="$suite/missing-cc" \
    "$compiler" run "$examples/basics/hello_world.hlo"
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
