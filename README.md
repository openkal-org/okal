# okal

A kernel whose programs are [openkal](https://github.com/openkal-org/openkal)'s: files, processes, tasks, terminals and
connections by one implementation, over a small port for each place it runs in. Where there is a system, `openkal-linux`,
`-macos` and `-windows` pass a program's calls on to it; okal is for where there is none. The program is the same file.

```mermaid
flowchart TB
  programs["programs: images of openkal (.oke)"]:::programs --> openkal(["openkal: what a program may ask"]):::standard
  openkal --> system["<b>system</b><br/>files and volumes, programs, terminals, connections"]:::system
  system -- okal.port --> base["<b>base</b><br/>tasks, memory, time, the start"]:::base
  system -- okal.port --> page["a web page"]:::place
  system -.-> drivers["drivers<br/>disk, network"]:::planned
  base --> openarch(["openarch: the processor"]):::standard
  drivers -.-> openhal(["openhal: devices"]):::standard
  openarch --> machine["a virtual machine, x86-64"]:::place
  openarch --> small["a microcontroller"]:::place
  openarch -.-> others["arm64, RISC-V with programs apart"]:::planned
  openhal -.-> machine
  classDef programs fill:#f3f4f6,stroke:#6b7280,color:#111827
  classDef standard fill:#dce8df,stroke:#5b7a66,color:#1f3327
  classDef system fill:#1e4e8c,stroke:#163a69,color:#ffffff
  classDef base fill:#bfd7f2,stroke:#1e4e8c,color:#12263f
  classDef place fill:#f7d9b5,stroke:#b9722a,color:#3d2409
  classDef planned fill:#ffffff,stroke:#8a8f98,color:#4b5563,stroke-dasharray:5 4
```

Blue is okal, green the standards it stands between, orange where it runs; what is dashed is planned.

| Where | State |
|---|---|
| a web page ([openkal-web](https://github.com/openkal-org/openkal-web)) | runs Luban OS, mcpp's and LLVM's programs |
| a virtual machine, x86-64 | programs in address spaces of their own; openkal's suite holds; no disk and no network yet |
| one program that is its own kernel, x86-64 | `base` linked with it (`examples/hello`) |
| a microcontroller, Cortex-M or RISC-V, in QEMU | tasks and time, under 3 KB with the program (`examples/tasks`) |

How much of it a machine has is chosen ([design](docs/design.md#how-much-of-it)). Nothing is released, and all changes.

## Parts

- `src/`: the system, C++23 modules. `platform/`: beneath it on a machine, `base` and `tasks`; and how mcpp builds for it.
- `apps/`: the kernel of a machine (`--features system` for all of it), the loader of images, and `okal-run`, a virtual
  machine for each program.

## Running and testing

`okal-run program.oke words...` runs a program on okal; `tools/check.sh` builds what it needs and checks all there is, on
Linux with KVM. Cases that run on okal are written as any others and built for openkal (`tests/machine`).

Documents: [design](docs/design.md) ([中文](docs/design.zh.md)), [how a volume is kept](docs/spec/volume.md). Apache-2.0.
