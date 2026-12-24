#!/usr/bin/env bash
set -euo pipefail
export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}"
cd "$(dirname "$0")"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
for test in migration028 ritual028 content028 alchemy028 interface028 qol0281 refinements0282 potions0283 audio029; do
  echo "=== $test (ASan + UBSan) ==="
  "${CXX:-c++}" -std=c++11 -O0 -g -no-pie -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -Itests/stubs016 "tests/test_${test}019.cpp" HollowKeep_Native_029/HKRefreshPanel.cpp -o "$TMP/$test"
  "$TMP/$test"
done
echo "=== audio hardware owner mock (ASan + UBSan) ==="
"${CXX:-c++}" -std=c++11 -O0 -g -no-pie -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -Itests/audio_stubs tests/test_audio_hardware.cpp -o "$TMP/audio-hw"
"$TMP/audio-hw"
