#!/usr/bin/env bash
#
# mayhem/test.sh — run the known-answer self-test build.sh produced (mayhem/out/stl_selftest) for
# the STL sources this integration compiles. Upstream's suite (tests/, lit + MSVC) cannot run on
# Linux. Each case prints PASS/FAIL; the counts go to a CTRF report.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

BIN=mayhem/out/stl_selftest
if [ ! -x "$BIN" ]; then
  echo "test.sh: $BIN missing — run mayhem/build.sh first" >&2
  emit_ctrf stl-selftest 0 1
  exit 1
fi
out=$("$BIN" 2>&1); rc=$?
echo "$out"
passed=$(grep -c '^PASS ' <<<"$out" || true)
failed=$(grep -c '^FAIL ' <<<"$out" || true)
# The self-test has 11 _Mbrtowc cases and 31 kernel cases per ISA level (at least scalar and SSE4.2).
expected_min=73
if [ "$rc" -ne 0 ] && [ "$failed" -eq 0 ]; then failed=1; fi
if [ $((passed + failed)) -lt "$expected_min" ]; then
  echo "test.sh: only $((passed + failed)) cases ran (expected >= $expected_min)" >&2
  failed=$((failed + expected_min - passed - failed))
fi
emit_ctrf stl-selftest "$passed" "$failed"
