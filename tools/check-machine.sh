#!/usr/bin/env bash
# Starts the kernel in a virtual machine, with programs as its loader and its files, and has openkal's conformance suite
# say what holds there: once put into memory as it is, and once as an image that the loader starts.
set -euo pipefail
cd "$(dirname "$0")/.."
here=$PWD
suite_of=0.27.8   # openkal's release whose suite it is
interfaces=core,env,time,random,fs,process,task,terminal,conn,datagram,space,timeout,map,region,event,unit,apart,send,whole,exec

work=$here/target/machine
mkdir -p "$work"
packages=${XLINGS_HOME:-$HOME/.xlings}/data/xpkgs
version_of() { sed -n "s/^$1 = \"\(.*\)\"\$/\1/p" xlings.toml; }
luban=$packages/xim-x-luban/$(version_of luban)/bin
# The one of the compiler that mcpp has installed by then, for itself or for everybody.
objcopy() {
  local found
  found=$(find "$packages/xim-x-llvm" "${MCPP_HOME:-$HOME/.mcpp}/registry/data/xpkgs/xim-x-llvm" -maxdepth 3 \
    -name llvm-objcopy 2> /dev/null | tail -1)
  [ -n "$found" ] || { echo "there is no llvm-objcopy"; return 1; }
  "$found" "$@"
}

# Builds a package for a target: the file of its program.
built() {  # DIRECTORY TARGET PROGRAM ARGUMENTS...
  local directory=$1 target=$2 program=$3
  shift 3
  (cd "$directory" && mcpp build --target "$target" --profile release "$@" >&2)
  find "$directory/target/$target" -name "$program" -type f -path '*/bin/*' | head -1
}
as_it_lies() { objcopy -O binary "$1" "$2" && chmod +x "$2"; }

as_it_lies "$(built apps/kernel x86_64-okal-musl kernel)" "$work/kernel"
rm -rf "$work/files"
mkdir -p "$work/files/bin" "$work/files/okal"
as_it_lies "$(built apps/loader x86_64-okal-program loader)" "$work/files/okal/loader"
as_it_lies "$(built examples/hello x86_64-okal-program hello)" "$work/files/bin/hello"

suite=$work/openkal/tests/cts
if [ ! -d "$work/openkal" ]; then
  git clone --quiet --depth 1 --branch "$suite_of" https://github.com/openkal-org/openkal "$work/openkal"
  cat >> "$suite/mcpp.toml" <<END

[target.'cfg(os = "okal")']
platform = { path = "$here/modules/platform" }
[target.'cfg(os = "openkal")']
platform = "openkal-platform@0.34.8"
END
fi
as_it_lies "$(built "$suite" x86_64-okal-program openkal-conformance --features "$interfaces")" "$work/files/bin/suite"
cp "$(built "$suite" x86_64-openkal openkal-conformance.oke --features "$interfaces")" "$work/files/bin/suite.oke"
chmod +x "$work/files/bin/suite.oke"
(cd "$work/files" && find . | LC_ALL=C sort | cpio -o -H newc --quiet) > "$work/files.cpio"

# What a machine says that is started with these words, in two minutes at most.
started() {
  timeout 120 "$luban/okrun" "$luban/mvm.oke" run --provider "$luban/openhal-cpu" --kernel "$work/kernel" \
    --initrd "$work/files.cpio" --memory 512M --append "$*" < /dev/null
}
holds() {  # WHAT FILE WORDS
  if grep -q "$3" "$2"; then echo "passed  $1"; else echo "failed  $1"; tail -40 "$2"; exit 1; fi
}
started /bin/hello one two > "$work/hello.txt"
holds "a program is put into memory as it is, and runs" "$work/hello.txt" "3 words, the last is two"
for program in suite suite.oke; do
  started "/bin/$program" > "$work/$program.txt" || true
  grep -a "DID NOT HOLD" "$work/$program.txt" || true
  holds "openkal's suite as $program: $(grep -a "^observations" "$work/$program.txt" || echo "no end")" \
    "$work/$program.txt" "the implementation conforms in every observation made"
done
