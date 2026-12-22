#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
set -eu
cd "$(dirname "$0")/.."
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -IRuntime tests/boot_paths.cpp -o "$d/paths"
"$d/paths"
