#!/usr/bin/env bash
# Configure and build the project.
# Usage: scripts/build.sh [--clean]
set -euo pipefail

cd "$(dirname "$0")/.."
build_dir=build

if [[ $# -gt 1 || ( $# -eq 1 && "$1" != "--clean" ) ]]; then
    echo "usage: $0 [--clean]" >&2
    exit 2
fi

if [[ $# -eq 1 ]]; then
    rm -rf "$build_dir"
fi

cmake -S . -B "$build_dir" -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build "$build_dir"
