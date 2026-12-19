#!/usr/bin/env bash
set -euo pipefail

project_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$project_dir"

command -v blastem >/dev/null 2>&1 || {
    echo "BlastEm is required to run the game." >&2
    exit 1
}

make
exec blastem out/rom.bin
