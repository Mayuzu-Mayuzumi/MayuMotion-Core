#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
set -eu
cd "$(dirname "$0")/.."
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -ISources Sources/GameFormat.c tests/game_format.c -o "$d/test"
"$d/test"
