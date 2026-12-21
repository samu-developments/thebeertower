#!/bin/sh
# Runs the usermods' tests on a PC (needs g++ and curl): sh firmware/test/run.sh
# They compile the real usermod sources against mock/wled.h, with a simulated scale, lever and clock.
set -e
cd "$(dirname "$0")"
out=${TMPDIR:-/tmp}/beertower-test
mkdir -p "$out"
[ -f "$out/ArduinoJson-v6.h" ] || curl -sSfL -o "$out/ArduinoJson-v6.h" \
  https://raw.githubusercontent.com/wled/WLED/a8e6cdf/wled00/src/dependencies/json/ArduinoJson-v6.h
for t in ${*:-test_*.cpp}; do
  g++ -std=gnu++17 -O1 -g -w -fsanitize=address,undefined -Imock -I"$out" -o "$out/${t%.cpp}" "$t"
  echo "== $t"
  "$out/${t%.cpp}"
done
