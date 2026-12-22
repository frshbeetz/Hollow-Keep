#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
for test in migration028 ritual028 content028 alchemy028 interface028 qol0281 refinements0282 potions0283; do
  echo "=== $test (ASan + UBSan) ==="
  "${CXX:-c++}" -std=c++11 -O0 -g -no-pie -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -Itests/stubs016 "tests/test_${test}019.cpp" HollowKeep_Native_0283/HKRefreshPanel.cpp -o "$TMP/$test"
  "$TMP/$test"
done
