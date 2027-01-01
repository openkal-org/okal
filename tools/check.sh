#!/usr/bin/env bash
# Checks what is here: tools/check.sh [format] [native] [small] [machine]; without a word all of them, the last where there
# is a /dev/kvm. The tools are those of xlings.toml.
set -euo pipefail
cd "$(dirname "$0")/.."
here=$PWD
asked=" ${*:-format native small$([ -w /dev/kvm ] && echo " machine" || true)} "
wants() { [[ $asked == *" $1 "* ]]; }

# Builds a package: the file of its program.
built() {  # DIRECTORY PROGRAM [TARGET [ARGUMENTS...]]
  local directory=$1 program=$2 target=${3:-}
  (cd "$directory" && mcpp build --profile release ${target:+--target "$target"} "${@:4}" >&2)
  find "$here/$directory/target" -type f -path "*/${target:-*}/release/bin/$program" | head -1
}

if wants format; then
  git ls-files '*.cpp' '*.cppm' | xargs clang-format --dry-run --Werror
  # The system knows neither where it runs nor what drives a device, and nothing here is a header.
  if grep -rnE '^(export )?import (okal\.base|mcpplibs\.openarch|openhal|ohal|kernel)' src; then exit 1; fi
  if git ls-files '*.h' '*.hpp' | grep .; then exit 1; fi
fi
if wants native; then
  for package in . platform/tasks apps/run; do (cd "$package" && mcpp test); done
fi
# The size of a program's code and constants, which is to be so many bytes at most.
fits() {  # FILE BYTES
  local size
  size=$(size "$1" | awk 'NR == 2 { print $1 + $2 }')
  echo "$(basename "$1"): $size bytes, $2 at most"
  [ "$size" -le "$2" ]
}

if wants small; then
  # An interrupt at each instruction at which one is taken.
  (cd tests/interrupted && mcpp run --profile release --target riscv64-none-elf)
  # Tasks alone, on processors with nothing below them: the cases, and the size of a sensor's program with its kernel.
  for target in thumbv7m-none-eabi riscv64-none-elf; do
    (cd tests/alone && mcpp run --profile release --target "$target")
    (cd examples/tasks && mcpp run --profile release --target "$target")
    fits "$(built examples/tasks okal-tasks-example "$target")" 3000
  done
fi
if wants machine; then
  OKAL_LOADER=$(built apps/loader loader x86_64-okal-loader)
  PATH=$(dirname "$(built apps/run okal-run)"):$PATH
  export OKAL_KERNEL=$here/target/kernel OKAL_LOADER PATH
  version=$(sed -n 's/^mcpplibs.openkal = "\(.*\)"$/\1/p' tests/machine/mcpp.toml) suite=target/openkal-$version
  [ -d "$suite" ] || {
    git clone --quiet --depth 1 --branch "$version" https://github.com/openkal-org/openkal "$suite"
    printf '\n[target.x86_64-openkal]\nplatform = "openkal-platform@0.34.9"\n' >> "$suite/tests/cts/mcpp.toml"
  }

  # A kernel with these features is no larger than its level is to be, and what it says it has does what openkal says of
  # it, by openkal's own cases.
  holds() {  # FEATURES KILOBYTES OF_THE_SUITE
    ln -f "$(built apps/kernel kernel x86_64-okal-kernel ${1:+--features "$1"})" "$OKAL_KERNEL"
    echo "the kernel with ${1:-no feature}"
    fits "$OKAL_KERNEL" $(($2 * 1000))
    okal-run "$(built "$suite/tests/cts" openkal-conformance.oke x86_64-openkal --features "$3")"
  }
  small=core,env,time,random,fs,process,task,terminal,timeout,region,exec,prof
  holds "" 150 "$small"
  holds system 300 "$small,conn,datagram,space,map,event,unit,apart,send,whole"

  # One program as its own kernel, and the same as an image that okal starts.
  okal-run --alone "$(built examples/hello hello x86_64-okal-musl)" one two
  okal-run "$(built examples/hello hello.oke x86_64-openkal)" one two
  # Cases that run on okal.
  (cd tests/machine && mcpp test --target x86_64-openkal --profile release)
fi
