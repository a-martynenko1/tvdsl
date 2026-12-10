#!/bin/bash
set -u
BIN=./funny_compiler
PASS=0
FAIL=0

for f in tests/pos_*.funny; do
    [ -e "$f" ] || continue
    out=$($BIN "$f" --semantic 2>&1)
    if [ -z "$out" ]; then
        PASS=$((PASS+1))
    else
        echo "FAIL (expected no errors): $f"
        echo "$out"
        FAIL=$((FAIL+1))
    fi
done

for f in tests/neg_*.funny; do
    [ -e "$f" ] || continue
    base=$(basename "$f" .funny)
    exp="tests/expected/$base.err"
    if [ ! -e "$exp" ]; then
        echo "SKIP (no expected): $f"
        continue
    fi
    out=$($BIN "$f" --semantic 2>&1)
    if diff -q <(echo "$out") "$exp" >/dev/null; then
        PASS=$((PASS+1))
    else
        echo "FAIL: $f"
        echo "--- expected ---"
        cat "$exp"
        echo "--- actual ---"
        echo "$out"
        FAIL=$((FAIL+1))
    fi
done

echo "passed: $PASS, failed: $FAIL"
[ "$FAIL" -eq 0 ]