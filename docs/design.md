# Design

What is marked *built* is there and tested. The rest says how it is going to be, and changes as it is built.

## 1. What it is

openkal states what a program may ask of a system: 21 interfaces, each there or not. An implementation is one of three kinds.

| Kind | Implementations | What it does |
|---|---|---|
| upon a system | openkal-linux, -macos, -windows, -freebsd, … | passes a call on to that system's kernel, which has the state |
| upon firmware | openkal-uefi, openkal-opensbi | has the few interfaces firmware can give, for one program |
| a kernel | **okal** | has the state itself, for many programs |

okal is for places that have no kernel for openkal's programs. What differs between such places is small and is asked for
by one interface, the **port**. Everything else is there once, so a program finds the same in a page as in a machine.

| Word | Meaning |
|---|---|
| machine | what one kernel holds: programs, files, streams, connections |
| keeper | whoever runs the kernel: a web page's worker, or the code a machine of its own starts with |
| port | what the kernel asks of the place it runs in (`okal::port`) |
| control | what the keeper asks of the kernel (`okal::control`) |
| worker | whatever runs a task: a worker of a page, a thread, a processor's time as the scheduler gives it |

## 2. Two layers, and how much of them

| Layer | Interfaces | Needs |
|---|---|---|
| **base** | abort, stream, memory, env, time, random, task, timeout | a processor, memory, a clock, a console |
| **system** | files, mapped files, regions, processes, spaces, terminals, connections, datagrams, events, secrets | programs apart from each other; a disk and a network where there are any |

`system` stands on the port. In a page the port is the page's, and there is no `base`: the browser has tasks, time and
memory. On a machine the port stands on `base`, which is okal's scheduler and its allocator. How a processor switches
tasks, takes a trap and maps a page is [openarch](https://github.com/openlifa/openarch)'s, for every architecture; `base`
decides who runs. What is left to write for an architecture is its start, its clock and its interrupt controller.

`base` by itself is for one program that is linked with it, on a processor without an MMU. An interface that is not there
is missing when the program is linked (openkal, clause 6.1), so a composition needs no name in openkal. These two names
are okal's own.

A program that is its own kernel has a C and a C++ library over `base`: openkal-musl and openkal-llvm-runtime need no
more. The kernel of many programs has neither *(built)*. Of the C++ library it uses the part that needs no system
([std-freestanding](https://github.com/mcpplibs/std-freestanding)), without exceptions or types at run time.

### How much of it

A place takes what it needs by the features of okal's packages. There are five choices, and none of them changes what an
interface means: what was left out is missing when a program is linked or started, or is an error.

| Choice | From | over | to |
|---|---|---|---|
| how tasks run | by when each is due, on one processor *(built)* | the kernel's long work interrupted too *(built)* | on several processors |
| how programs are apart | one program *(built)* | by checks that a translation puts into the code, without an MMU | by address spaces *(built)* |
| memory | fixed when the kernel is built | | given out by pages *(built)* |
| interfaces | tasks, time, an end | those of `base` *(built)* | all of openkal *(built)* |
| where drivers are | none *(built)* | in the kernel | in programs |

Five levels have names and a limit of size. Each has the tasks of the one before it, by the same code, and adds to it.

| Level | Has | For | Limit | Now |
|---|---|---|---|---|
| tasks | tasks and their claims, waiting at a word, a clock; no memory that is given out | sensors, control, microcontrollers | 3 KB | 2.6 KB on a Cortex-M3, 2.8 on 64-bit RISC-V, each with a sensor's program |
| base | memory, streams, random numbers, arguments | one program | 16 KB | 12 KB on x86-64, with address spaces |
| small | programs, files in memory, pipes, terminals | a device with one purpose | 150 KB | 136 KB |
| system | all of openkal but devices | virtual machines, containers | 300 KB | 185 KB |
| whole | a disk and a network | machines of every kind | 500 KB | planned |

The size is the code and the constants of a kernel, with nothing of a program. It is built for size and seen whole at the link,
which is as fast here as a build for speed: a call 590 ns, a file of 1 MiB written in 82 µs, in a virtual machine.

*Built* for the interfaces of a kernel of many programs: without a feature it is `small`, with `system` it has all, and
each of `connections` (22 KB), `copies` (12), `events` (13), `maps` (3), `secrets` (2) and `units` (5) is added by itself.

- **One table decides.** A program reaches the kernel by the names of openkal's functions alone. Which of them lead to
  one of the kernel's is chosen as it is built; what nothing leads to is not linked, with all that only it used. No part
  of the kernel asks whether another is there.
- **What is left out says so.** Its name answers `kal_err_not_supported`, its interface is not among `kal_interfaces`, and
  properties that rest on it are not claimed. An image names the interfaces it cannot do without, so its loader refuses
  it by name before it runs. `okal-run --needs program.oke` tells the features for it, as `mcpp build --features` takes them.
- **Each choice is held to openkal.** `tools/check.sh` builds `small` and `system`, compares their sizes with the limits and
  runs openkal's conformance suite for the interfaces of each.

## 3. The kernel *(built)*

- **A call stays where it was made.** The worker that runs the program runs the kernel's code for it. No message is sent
  and nobody is woken; a call that has nothing to wait for takes 13 ns in a page.
- **Waiting is at a word.** A task waits at a word of its own (`port::wait`), and whoever provides what it waits for wakes
  it. That is all a place has to have for it: a futex, an atomic wait of WebAssembly, a scheduler's queue.
- **One lock.** All shared state is behind one lock, held for the time of a call and never while waiting. Its word names
  who holds it. A worker may be taken away at any moment; one that was retired before changes nothing any more, and the
  lock is taken from it.
- **Whoever is due first runs first** *(built, `platform/tasks`)*. A task is due a while after its turn began: 4 ms later, or 50 ms or a
  second where it claims less (`kal_task_set_priority`). So one that waits goes before one that computes, one that claims
  little has its turn all the same, and nobody is ready without end. An urgent task is always due. It is the earliest virtual
  deadline first of BFS (C. Kolivas, 2009), in one line for each processor.
- **Long work gives way.** An interrupt is taken where a program runs, and in the kernel between the pages it copies, gives back
  or shares. Whoever holds the lock is due no later than whoever waits for it, and long work lets those that wait have the
  lock between its parts. A task that sleeps goes on 3 µs late while another computes, and usually within 60 µs while
  another writes 8 MiB at once.
- **An interrupt may come anywhere** *(tested at each instruction, `tests/interrupted`)*. On a RISC-V processor whose clock is the
  instructions it ran, everything a task may ask is asked again and again, with an alarm one instruction further each time. Of 3,261
  instructions an interrupt is taken at 887; it waits for 319 at most, which is the longest the order of the tasks is being changed.
- **Bytes of a program pass one place.** An address of a program is a number to the kernel. Only the port's `read`, `write`,
  `clear` and `load` take it, and check it. A wrong pointer is an error of the call.
- **What runs out is an answer** *(built)*. A call for which there is no memory says so, whatever it was for, and what was
  there stays. The kernel keeps a part for what it has begun (1 MiB on a machine), and a function that is going to make
  something asks first whether that part is whole. On a machine of 64 MiB a program takes all there is of memory, pipes,
  queues, files, tasks and programs, one after another; it has as much the second time, and other programs start.
- **A kernel that fails says so.** Where a worker is stopped in the midst of a change nobody can go on. The machine ends,
  every program with it, and whoever waits for one learns why.

One lock is enough for a page and for machines of a few processors. Many processors need it divided; the objects it
guards are counted and named for that, and nothing is done before a measurement asks for it.

## 4. Files, connections, secrets *(built)*

Directories and names are in memory. The bytes of a file are in parts of 64 KiB, in memory, on the medium, or in both.
The [volume](spec/volume.md) has one form in every place, so a disk of a machine and a page's file hold the same.

- **Changes go to new places.** Parts are written where nothing is, then a batch that names them, with a flush between. A
  cut leaves the batch valid or not, and the volume new or old.
- **What is written is a snapshot** without stopping the programs. A part that is changed meanwhile is copied first.
- **What the medium has may leave memory**, the longest unused first. Files may be larger than memory.
- **A miss does not stop others.** A task that needs a part lets the lock go and waits for it.

Connections between programs, and those to the machine's own loopback, are objects of the kernel. An address outside is a
*way*, whose bytes the kernel keeps in a ring: a page hands them to a carrier, a machine to its TCP/IP. Without a network
the interfaces are there, and reach the loopback.

Secrets are asked of the keeper, a task at a time. The kernel keeps none and overwrites what passed through it.

## 5. Where it runs

| Place | Programs are apart by | Time and tasks | Medium | State |
|---|---|---|---|---|
| a web page | a memory of WebAssembly each | workers | a file of the page | built, in openkal-web |
| one program of Linux | nothing: it is the program | threads | a file | built, for tests |
| a virtual machine, x86-64 | address spaces | `base` | virtio, next; until then its files are those it was started with | built |
| the same, arm64 and RISC-V | address spaces | `base` | virtio | after it |
| a board with an MMU | address spaces | `base` | its own driver | the port is the same; a board is needed to try |
| a microcontroller, Cortex-M or RISC-V | nothing: one program | `platform/tasks` alone | none | tasks and time built, in QEMU |

The virtual machine is the one [openhal](https://github.com/openlifa/openhal) describes (part two): a console, a random
source, disks and a network as virtio, an arm64 or x86-64 kernel started as a Linux is.
[mvm](https://github.com/luban-os/mvm) gives it without a change.

### On a machine *(built for x86-64)*

- **A program is an ok image in an address space of its own.** The kernel reads no program's file as a program. It puts
  openkal-image's runner into the new space, as it is, and begins it there without rights; that reads the image and goes
  on as the program. The runner is the one every other system uses, built over openkal as any program is, without a change.
- **A program is built for openkal, and for nothing else.** okal has a target of its own only for what is beneath programs: the
  kernel, and the runner. A file that Linux runs by `okrun` is run here as it is.
- **openkal is entered by names.** The kernel shows every program a few pages with a table of openkal's functions by their
  names; each asks the kernel by a trap. A program is bound by name as it starts, so the loader and the kernel need not be
  of one version.
- **Memory is there once it is touched.** A page belongs to a program, to a program and its copy until one of them writes
  there, or to a file: whoever has the same part of the same file has the same page. What is asked for beyond what is free
  is refused where it is asked for, and not where it is touched.
- **Memory in one piece is not needed.** What lies in one piece and is not there so is mapped from single pages, with a page
  left out behind it. Every stack of the kernel lies so, 32 KiB each, and one that is too short is noticed at once.
- **What runs is not written, and what is written does not run.** `openkal.exec` is the only way from one to the other.
- **One processor is used** so far.

## 6. Devices

What the kernel needs of a device it asks by [openhal](https://github.com/openlifa/openhal)'s contract for its class: a
**disk** under the volume, a **network card** under TCP/IP, a **console**. It depends on those declarations as it does on
openkal's, and on no driver. Where the driver is, the kernel does not know, and its code is the same.

| The driver is | How it is called | What gives it registers, an interrupt and memory |
|---|---|---|
| in the kernel | directly | `base` |
| a program | by openhal's conversation, as any program uses a device | the kernel, as a directory it may open |

- **One driver for both.** It is called, or told of an interrupt, and returns: it makes no task and does not wait. Whoever
  puts a machine together chooses the place.
- **A request is submitted, and its end is told.** Nobody waits in a driver, so a kernel can have many requests on their way,
  and one that is late is not one that failed.
- **Where they are by default.** Disk, network card and console are in the kernel, which needs them first. Displays,
  sound, input and graphics are programs: the kernel gives them their device, and others use them as on every other system.
- **A kernel that depends on a program for its disk** holds to rules. The driver comes from what the machine was started
  with, not from that disk, and its memory is set aside. Each request has a bound. A driver that stood still or ended is
  started again after the device was reset, and what was not flushed is written again in its order.
- **Without an IOMMU** whoever may give memory to a device may write to all of it. A driver is then trusted with the whole
  machine, wherever it runs.

An ordinary computer or a telephone as a host is not aimed at now, and needs no other kernel later. There are three ways
to one, and they can be mixed: okal in a virtual machine of the system there; a small Linux that has the hardware and gives
it on as virtio; drivers of its own. What they need of the kernel is said here so that it is not built out of reach: devices
that come and go, several processors, a system that sleeps, memory that is given to a device.

## 7. A machine is a value

All of a machine's state is in the kernel, its programs' memory and the volume, and what nobody foresees comes in by the
port and the devices alone. So a machine can be kept, gone back to, and begun twice.

| | What is kept | A page | A machine of its own |
|---|---|---|---|
| the volume *(built)* | all files, [by a name for a batch of the log](spec/volume.md#5-snapshots) | yes | yes |
| the whole machine *(planned)* | the programs as they run, with the volume | no: an engine does not let a stack of WebAssembly be read | yes |
| a run *(planned)* | what came in, so that the run can be repeated | for a program of one task | with one processor |

A snapshot of the volume is taken while programs run, and is of one moment. It costs the writing of the volume's batch,
which names the files and where their parts are and has none of their bytes. What it has is not written over until it is
removed. Going back is opening the volume by its name; a copy of it is a volume of its own.

One machine that is begun twice has the same random numbers in its programs' libraries, which the kernel cannot see; so the second
is for trying, and not for keeping. Connections are broken in it, and the kernel's own source is seeded again. A whole
machine is read only by the version that kept it; a volume by every later one.

## 8. How it is held to openkal

- openkal's conformance suite decides, in every place. In a virtual machine all 565 observations it makes hold, and the
  341 that concern the kernel `small`. What okal cannot do is an interface that is missing, a property or an error, and never a
  third behaviour.
- Cases of okal's own run on it as any program does (`tests/machine`): they are written with
  [mtest](https://github.com/mcpp-community/mtest), built for openkal, and `okal-run` has a virtual machine for each file of
  them, which takes a tenth of a second. What calls, files and programs cost is measured there as well.
- The kernel is ordinary C++. With the feature `native` it is an implementation of openkal within one program of Linux,
  which the cases of `tests` run on.
- The store is written to a medium that records every write. The volume is read again from the state after each of them,
  with what was not flushed present, absent, present in part, and torn.
- Every single failure: the same work is repeated, and each time the next thing the kernel asks its place for (a program's
  bytes, memory, a task) is not done. The call says so, nothing is left behind, and the work is then done as before
  (`tests/failures_test.cpp`).
- Linked into a page, the cases of openkal-web run over it in Node, WebKit, Firefox and Chromium.

## 9. Alternatives

| | why not |
|---|---|
| a kernel for each place | each would differ in what the suite does not ask, and every correction would be made more than once |
| a Linux in every place | a page cannot run one at a usable speed, it takes longer to start, and its programs are not openkal's |
| a kernel in one worker that others send messages to | two wakings for every call, and a queue in front of everything |
| the port as an object with virtual functions | every copy of a program's bytes would be an indirect call; there is one port in one program |
| loading images in the kernel | the kernel would read files of strangers; the loader is there already and runs without rights |
| a small kernel beside the large one | two schedulers and two meanings of waiting; the large one begins with the small one's tasks |
| a target of okal's own for programs | each program would be built once more, and libraries would have to know okal |
| a C library beneath the kernel | with one the kernel had 1152 KB, and 287 without, built alike; for files, connections and locales that it has itself or does not use |
