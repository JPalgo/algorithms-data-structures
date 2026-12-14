#!/bin/sh
# End-to-end checks of the command-line demos.
#
#   sh tests/smoke.sh <bin-dir> [exe-suffix]
#
# Each case feeds a fixed input to a demo and compares stdout with the stored
# expectation. Two implementations of the same structure must print the same
# thing, so the array/linked variants share one expected file, and randomly
# generated command streams are checked differentially.
set -u

bin=${1:?usage: smoke.sh <bin-dir> [exe-suffix]}
ext=${2:-}
here=$(cd "$(dirname "$0")" && pwd)
data="$here/smoke"
words="$here/../examples/data/words.txt"
failures=0
cases=0

run() { name=$1; shift; "$bin/$name$ext" "$@"; }

# expect <label> <expected-file> <input-file> <demo> [args...]
expect() {
    label=$1; expected=$2; input=$3; shift 3
    cases=$((cases + 1))
    actual=$(run "$@" < "$input" 2>&1 | tr -d '\r')
    if [ "$actual" = "$(tr -d '\r' < "$expected")" ]; then
        echo "[ ok ] $label"
    else
        echo "[FAIL] $label"
        echo "--- expected"; tr -d '\r' < "$expected"
        echo "--- actual"; echo "$actual"
        failures=$((failures + 1))
    fi
}

# same <label> <a> <b>: two captured outputs must be identical
same() {
    cases=$((cases + 1))
    if [ "$2" = "$3" ]; then echo "[ ok ] $1"; else echo "[FAIL] $1"; failures=$((failures + 1)); fi
}

expect "stack (array)"  "$data/stack.expected" "$data/stack.in" stack_cli
expect "stack (linked)" "$data/stack.expected" "$data/stack.in" stack_cli --linked
expect "queue (ring buffer)" "$data/queue.expected" "$data/queue.in" queue_cli
expect "queue (linked)"      "$data/queue.expected" "$data/queue.in" queue_cli --linked
expect "list"           "$data/list.expected"  "$data/list.in"  list_cli
expect "infix -> postfix" "$data/rpn.expected" "$data/rpn.in" rpn_cli
expect "infix -> value"   "$data/rpn_eval.expected" "$data/rpn.in" rpn_cli --eval
expect "radix sort"     "$data/sorted.expected" "$data/numbers.in" radix_cli
expect "heap sort"      "$data/sorted.expected" "$data/numbers.in" radix_cli --heap
expect "graph (list)"   "$data/graph.expected" "$here/../examples/data/graph.txt" graph_cli
sed 's/^directed list /directed matrix /' "$here/../examples/data/graph.txt" > "$data/graph_matrix.tmp"
expect "graph (matrix)" "$data/graph.expected" "$data/graph_matrix.tmp" graph_cli
rm -f "$data/graph_matrix.tmp"

cases=$((cases + 1))
actual=$(printf 'apple\nunknown\nwater\n' | run dict_cli "$words" 2>&1 | tr -d '\r')
if [ "$actual" = "$(printf 'jablko\n-\nwoda')" ]; then echo "[ ok ] dictionary"; else echo "[FAIL] dictionary"; failures=$((failures + 1)); fi

for seed in 1 2 3; do
    gen=$(run command_generator stack 20000 $seed | tr -d '\r')
    a=$(printf '%s\n' "$gen" | run stack_cli | tr -d '\r' | cksum)
    b=$(printf '%s\n' "$gen" | run stack_cli --linked | tr -d '\r' | cksum)
    same "random stack stream, seed $seed: array == linked" "$a" "$b"

    gen=$(run command_generator queue 20000 $seed | tr -d '\r')
    a=$(printf '%s\n' "$gen" | run queue_cli | tr -d '\r' | cksum)
    b=$(printf '%s\n' "$gen" | run queue_cli --linked | tr -d '\r' | cksum)
    same "random queue stream, seed $seed: ring == linked" "$a" "$b"
done

a=$(run command_generator list 100 5 | tr -d '\r' | cksum)
b=$(run command_generator list 100 5 | tr -d '\r' | cksum)
same "generator is deterministic for a fixed seed" "$a" "$b"

# Malformed input must fail with a message and a non-zero exit status.
cases=$((cases + 1))
if printf '2\nA 1\nX\n' | run stack_cli >/dev/null 2>&1; then
    echo "[FAIL] stack_cli rejects unknown commands"; failures=$((failures + 1))
else
    echo "[ ok ] stack_cli rejects unknown commands"
fi

echo
echo "$cases smoke cases, $failures failed"
[ "$failures" -eq 0 ]
