#!/usr/bin/env bash
# Differential tests: compile each program in test/programs/ with Kiln and
# with clang, run both, and report any difference in stdout or exit code.
#
# Usage (from the repo root, after `make`):
#   test/compare.sh                         # every program
#   test/compare.sh test/programs/foo.c     # just the ones given
#
# Environment overrides: KILN (default bin/compiler), CLANG (default: clang,
# else the newest clang-NN on PATH).

set -u

cd "$(dirname "$0")/.."

KILN=${KILN:-bin/compiler}
if [ -z "${CLANG:-}" ]; then
	CLANG=$(command -v clang || compgen -c clang- | grep -E '^clang-[0-9]+$' | sort -V | tail -n 1)
fi

if [ ! -x "$KILN" ]; then
	echo "error: $KILN not found; run 'make' first" >&2
	exit 2
fi
if [ -z "$CLANG" ] || ! command -v "$CLANG" >/dev/null; then
	echo "error: clang not found; set CLANG=..." >&2
	exit 2
fi

if [ $# -gt 0 ]; then
	programs=("$@")
else
	programs=(test/programs/*.c)
fi

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

passed=0
failed=()

for src in "${programs[@]}"; do
	name=$(basename "$src" .c)
	dir="$work/$name"
	mkdir -p "$dir"
	reason=""

	# Reference: clang compiles the C source directly.
	if ! "$CLANG" -w "$src" -o "$dir/ref" 2>"$dir/ref_build.txt"; then
		reason="clang could not compile it: $(head -n 1 "$dir/ref_build.txt")"
	# Kiln appends ".ll" to the output name itself.
	elif ! "$KILN" "$src" "$dir/kiln" >"$dir/kiln_build.txt" 2>&1 || [ ! -f "$dir/kiln.ll" ]; then
		reason="Kiln produced no IR: $(head -n 1 "$dir/kiln_build.txt")"
	elif ! "$CLANG" -w "$dir/kiln.ll" -o "$dir/kiln" 2>"$dir/kiln_link.txt"; then
		reason="clang rejected Kiln's IR: $(head -n 1 "$dir/kiln_link.txt")"
	else
		timeout 5 "$dir/ref" >"$dir/ref_out.txt" 2>/dev/null
		ref_code=$?
		timeout 5 "$dir/kiln" >"$dir/kiln_out.txt" 2>/dev/null
		kiln_code=$?

		if [ "$ref_code" -ne "$kiln_code" ]; then
			reason="exit code: clang $ref_code, kiln $kiln_code"
		elif ! cmp -s "$dir/ref_out.txt" "$dir/kiln_out.txt"; then
			reason="stdout differs:
$(diff "$dir/ref_out.txt" "$dir/kiln_out.txt" | head -n 10)"
		fi
	fi

	if [ -z "$reason" ]; then
		echo "PASS  $name"
		passed=$((passed + 1))
	else
		echo "FAIL  $name ($reason)"
		failed+=("$name")
	fi
done

total=${#programs[@]}
echo
echo "$passed/$total passed."
if [ ${#failed[@]} -gt 0 ]; then
	echo "Failed: ${failed[*]}"
	exit 1
fi
