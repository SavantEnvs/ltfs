#!/usr/bin/env bash
#
# mayhem/test.sh — RUN the known-answer self-test that mayhem/build.sh built (/mayhem/ltfs_selftest):
# it parses a seed LTFS index and label and checks the resulting values (generation, uuid, file tree,
# sizes, extents, xattrs, symlink, index criteria, name normalisation). Counts PASS/FAIL lines.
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

# The self-test must have run EXPECTED checks; a binary that does nothing counts the missing ones as failures.
EXPECTED=31
[ -x /mayhem/ltfs_selftest ] || { echo "ltfs_selftest missing: mayhem/build.sh did not build it" >&2; emit_ctrf ltfs-selftest 0 1; exit 1; }
out=$(/mayhem/ltfs_selftest mayhem/fuzz_xml_index/testsuite/basic.xml mayhem/fuzz_xml_label/testsuite/label.xml 2>&1)
rc=$?
echo "$out"
passed=$(printf '%s\n' "$out" | grep -c '^PASS ')
failed=$(printf '%s\n' "$out" | grep -c '^FAIL ')
[ "$rc" -eq 0 ] || failed=$(( failed + 1 ))
[ $(( passed + failed )) -ge "$EXPECTED" ] || failed=$(( failed + EXPECTED - passed - failed ))
emit_ctrf ltfs-selftest "$passed" "$failed"
