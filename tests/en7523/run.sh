#!/bin/sh
# SPDX-License-Identifier: BSD-3-Clause
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
driver="$root/plat/ecnt/common/drivers/ddr_cal/en7523"

"${HOSTCC:-cc}" -std=c99 -Wall -Wextra -Werror -O2 \
	-fsanitize=undefined -fno-sanitize-recover=all \
	-I"$root/tests/en7523/include" -I"$driver" \
	"$root/tests/en7523/test_dramc.c" "$driver/hal_io.c" \
	"$driver/dramc.c" -o "$work/test-dramc"
"$work/test-dramc"
