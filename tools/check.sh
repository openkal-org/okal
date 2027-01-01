#!/usr/bin/env bash
# Checks what is here: tools/check.sh [format] [native] [machine]; without a word the first two, and the third where there
# is a /dev/kvm. The tools are those of xlings.toml.
set -euo pipefail
cd "$(dirname "$0")/.."
asked=" ${*:-format native$([ -w /dev/kvm ] && echo " machine" || true)} "
wants() { [[ $asked == *" $1 "* ]]; }

if wants format; then
  git ls-files '*.cpp' '*.cppm' '*.h' | xargs clang-format --dry-run --Werror
fi
if wants native; then (cd modules/native && mcpp test); fi
if wants machine; then tools/check-machine.sh; fi
