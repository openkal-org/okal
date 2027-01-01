#!/usr/bin/env bash
# Checks what is here: tools/check.sh [format] [native]; without a word both. The tools are those of xlings.toml.
set -euo pipefail
cd "$(dirname "$0")/.."
asked=" ${*:-format native} "
wants() { [[ $asked == *" $1 "* ]]; }

if wants format; then
  git ls-files '*.cpp' '*.cppm' | xargs clang-format --dry-run --Werror
fi
if wants native; then (cd modules/native && mcpp test); fi
