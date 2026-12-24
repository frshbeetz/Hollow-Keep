#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
for test in game refresh menu controls workshop ui endless items draftbook rules playtest020 regressions021 physical battery storage024 archive024 playtest024 legacy024 manager024 interface025 guild025 templates025 creation025 release025 memory0251 town026 adventurers027 resume027 migration028 ritual028 content028 alchemy028 interface028 qol0281 refinements0282 potions0283 audio029; do
  echo "=== $test ==="
  "${CXX:-c++}" -std=c++11 -O0 -Itests/stubs016 "tests/test_${test}019.cpp" HollowKeep_Native_029/HKRefreshPanel.cpp -o "$TMP/$test"
  "$TMP/$test"
done
echo "=== audio hardware owner mock ==="
"${CXX:-c++}" -std=c++11 -O0 -Wall -Wextra -Wno-unused-variable -Itests/audio_stubs tests/test_audio_hardware.cpp -o "$TMP/audio-hw"
"$TMP/audio-hw"
