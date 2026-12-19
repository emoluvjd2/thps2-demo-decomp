#!/usr/bin/env bash
# Compile every source file and discard the generated assembly.
set -euo pipefail
exec bash "$(dirname -- "$0")/build.sh" "$@" --check
