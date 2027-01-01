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

## 2. Two layers

| Layer | Interfaces | Needs |
|---|---|---|
| **base** | abort, stream, memory, env, time, random, task, timeout | a processor, memory, a clock, a console |
| **system** | files, mapped files, regions, processes, spaces, terminals, connections, datagrams, events, secrets | programs apart from each other; a disk and a network where there are any |

`system` stands on the port. In a page the port is the page's, and there is no `base`: the browser has tasks, time and
memory. On a machine the port stands on `base`, which is okal's scheduler and its drivers.

`base` by itself is for one program that is linked with it, on a processor without an MMU. An interface that is not there
is missing when the program is linked (openkal, clause 6.1), so a composition needs no name in openkal. These two names
are okal's own.

`base` is also what the kernel's own C and C++ library stands on: openkal-musl and openkal-llvm-runtime need no more.
okal so is a program of openkal itself, and a place that has firmware's openkal can start it.

## 3. The kernel *(built)*

- **A call stays where it was made.** The worker that runs the program runs the kernel's code for it. No message is sent
  and nobody is woken; a call that has nothing to wait for takes 13 ns in a page.
- **Waiting is at a word.** A task waits at a word of its own (`port::wait`), and whoever provides what it waits for wakes
  it. That is all a place has to have for it: a futex, an atomic wait of WebAssembly, a scheduler's queue.
- **One lock.** All shared state is behind one lock, held for the time of a call and never while waiting. Its word names
  who holds it. A worker may be taken away at any moment; one that was retired before changes nothing any more, and the
  lock is taken from it.
- **Bytes of a program pass one place.** An address of a program is a number to the kernel. Only the port's `read`, `write`,
  `clear` and `load` take it, and check it. A wrong pointer is an error of the call.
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
| a virtual machine, x86-64 | address spaces | `base` | virtio | next |
| the same, arm64 and RISC-V | address spaces | `base` | virtio | after it |
| a board with an MMU | address spaces | `base` | its own driver | the port is the same; a board is needed to try |
| a microcontroller | nothing: one program | `base` alone | none | may be built beside the machine |

The virtual machine is the one [openhal](https://github.com/openlifa/openhal) describes (part two): a console, a random
source, disks and a network as virtio, an arm64 or x86-64 kernel started as a Linux is.
[mvm](https://github.com/luban-os/mvm) gives it without a change.

On a machine a program is an ok image in an address space of its own. The kernel reads no program's file as a program:
it maps openkal-image's loader, which was placed when the kernel was built, and the file's bytes, and enters the loader in
the program's own space and without rights. The loader is the one every other system uses. `kal_*` are entries of a page
the kernel maps, and lead into it by a trap.

## 6. Drivers

openhal describes a device from two sides, a program's (HAL) and a kernel's. okal uses the kernel's side for what the
kernel itself needs, and that is three kinds: a **medium**, a **network** device, and a **console**. A driver is behind one
small interface for each kind, whatever its hardware is, and comes and goes while the kernel runs.

Displays, sound, input and graphics are not the kernel's. A driver for one is a program that was given that device and
nothing else: its registers, its interrupt, memory it may give to it. Others reach it by openhal's side for programs, as
on every other system.

An ordinary computer or a telephone as a host is not aimed at now, and needs no other kernel later. There are three ways
to one, and they can be mixed: okal in a virtual machine of the system there; a small Linux that has the hardware and gives
it on as virtio; drivers of its own. What they need of the kernel is said here so that it is not built out of reach: devices
that come and go, several processors, a system that sleeps, memory that is given to a device.

## 7. How it is held to openkal

- openkal's conformance suite decides, in every place. What okal cannot do is an interface that is missing, a property or
  an error, and never a third behaviour.
- The kernel is ordinary C++. Linked with the port of `modules/native` it is an implementation of openkal within one
  program, which its own tests and the suite run on.
- The store is written to a medium that records every write. The volume is read again from the state after each of them,
  with what was not flushed present, absent, present in part, and torn.
- Linked into a page, the cases of openkal-web run over it in Node, WebKit, Firefox and Chromium.

## 8. Alternatives

| | why not |
|---|---|
| a kernel for each place | each would differ in what the suite does not ask, and every correction would be made more than once |
| a Linux in every place | a page cannot run one at a usable speed, it takes longer to start, and its programs are not openkal's |
| a kernel in one worker that others send messages to | two wakings for every call, and a queue in front of everything |
| the port as an object with virtual functions | every copy of a program's bytes would be an indirect call; there is one port in one program |
| loading images in the kernel | the kernel would read files of strangers; the loader is there already and runs without rights |
