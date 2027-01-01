# okal

A kernel whose programs are [openkal](https://github.com/openkal-org/openkal)'s: files, processes, tasks, terminals and
connections by one implementation, over a small port for each place it runs in.

openkal says what a program may ask of a system. Where there is a system, `openkal-linux`, `-macos` and `-windows` pass
that on to it. okal is for where there is none: a web page, a virtual machine, a board. A program is the same everywhere,
and openkal's own suite decides everywhere whether it finds what it should.

```text
 programs of openkal
 ───────────────────────── openkal ─────────────────────────
 system   files and volumes, processes, terminals, connections, rights
 ─ ─ ─ ─ ─ ─ ─ ─ ─ ─ ─ ─ ─ okal.port ─ ─ ─ ─ ─ ─ ─ ─ ─ ─ ─ ─ ─
 base     tasks, memory, a start │ or what the place has of them
 ─────── openarch ───────┬──────────── openhal ─────────────
 the processor           │ drivers, in the kernel or as programs
```

| Where | State |
|---|---|
| a web page ([openkal-web](https://github.com/openkal-org/openkal-web)) | runs Luban OS, mcpp's and LLVM's programs |
| within one program of Linux (`modules/native`) | for tests |
| a virtual machine, x86-64 | `base` starts a program of C++23 in mvm; `system` is being built |
| arm64, RISC-V, boards, microcontrollers (`base` alone) | planned: [design](docs/design.md#5-where-it-runs) |

Nothing is released, and what is described here changes without notice.

## Parts

- `src/`: the kernel, C++23 modules over the standard library. It names no system and no processor.
- `modules/names`: openkal's C names over it, for what is linked with it.
- `modules/machine`, `modules/platform`: `base` for x86-64, and how mcpp builds a program upon it (`examples/hello`).
- `modules/native`: the port to one program of Linux, and the kernel's tests.

## Building and testing

```
cd modules/native && mcpp test        # Linux
tools/check.sh                        # the format, and the same
```

## Documents

- [Design](docs/design.md) ([中文](docs/design.zh.md))
- [How a volume is kept](docs/spec/volume.md)

Apache-2.0.
