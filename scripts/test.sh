#!/usr/bin/env bash
# Run the tests in build/.
# Usage: scripts/test.sh [name-filter] [repeat-count]
#   Use "" as the filter to repeat all tests, e.g. scripts/test.sh "" 50
set -euo pipefail

cd "$(dirname "$0")/.."
build_dir=build

if [[ $# -gt 2 ]]; then
    echo "usage: $0 [name-filter] [repeat-count]" >&2
    exit 2
fi

args=(--test-dir "$build_dir" --output-on-failure --no-tests=error)

if [[ -n "${1:-}" ]]; then
    args+=(-R "$1")
fi

if [[ -n "${2:-}" ]]; then
    args+=(--repeat "until-fail:$2")
fi

ctest "${args[@]}"
