#!/bin/sh
set -eu
cd "$(dirname "$0")"
out=$(mktemp)
trap 'rm -f "$out"' EXIT
c++ -std=c++17 -O2 -Wall -Wextra -Werror ../native/host_link.cpp host_link_test.cpp -o "$out"
"$out"
c++ -std=c++17 -O2 -Wall -Wextra -Werror ../native/capabilities.cpp probe_test.cpp -o "$out"
"$out"
