#!/usr/bin/env bash
# build_and_verify.sh — EvidenceKit RT build + full verification gate
# Runs on the host (Linux/WSL) with gcc, and inside QNX 8.0 with qcc.
#
# Usage:
#   ./scripts/build_and_verify.sh            # gcc build + selftest + all scenarios
#   CC=qcc ./scripts/build_and_verify.sh     # QNX build (run inside QNX target or SDP shell)
set -euo pipefail
cd "$(dirname "$0")/.."

CC="${CC:-gcc}"
CFLAGS="${CFLAGS:--std=c11 -Wall -Wextra -Werror -O2}"

echo "== EvidenceKit RT verification gate =="
echo "CC=$CC CFLAGS=$CFLAGS"

mkdir -p build evidence
$CC $CFLAGS -o build/ek_runner src/evidencekit_rt.c src/ek_runner.c
echo "BUILD=PASS ($CC)"

echo "-- selftest --"
./build/ek_runner --selftest | tee evidence/selftest.log
if ! grep -q "SELFTEST=PASS" evidence/selftest.log; then
    echo "GATE=FAIL (selftest)"; exit 1
fi

echo "-- fault-injection scenarios --"
for s in scenarios/*.jsonl; do
    name=$(basename "$s" .jsonl)
    ./build/ek_runner --scenario < "$s" | tee "evidence/${name}.receipts.log" > /dev/null
    echo "scenario $name: $(wc -l < "evidence/${name}.receipts.log") receipts"
done

echo "GATE=PASS"
