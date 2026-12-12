#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
for test in game refresh menu controls workshop ui endless items draftbook rules playtest020 regressions021 physical; do
  echo "=== $test ==="
  "${CXX:-c++}" -std=c++11 -O2 -Itests/stubs016 "tests/test_${test}019.cpp" HollowKeep_Native_022/HKRefreshPanel.cpp -o "$TMP/$test"
  "$TMP/$test"
done
