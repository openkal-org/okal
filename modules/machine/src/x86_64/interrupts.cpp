// What takes a processor out of a program's course: faults, the timer, devices.
#include <openkal/time.h>

#include "../tasks.h"
#include "machine.h"

namespace {

constexpr unsigned kFaults = 32, kTimer = 32, kSpurious = 255, kGates = 256;
constexpr unsigned short kCode = 16, kTask = 32;

struct Gate {
    unsigned short low, selector;
    unsigned char stack, kind;
    unsigned short middle;
    unsigned high, zero;
};
static_assert(sizeof(Gate) == 16);

// The task's state is where the processor finds a stack for a fault that has none.
struct [[gnu::packed]] State {
    unsigned reserved;
    kal_u64 stacks[3], reserved1, others[7], reserved2;
    unsigned short reserved3, ports;
};
static_assert(sizeof(State) == 104);

struct [[gnu::packed]] Table {
    unsigned short last;
    const void* at;
};

alignas(16) kal_u64 g_segments[6];
alignas(16) Gate g_gates[kGates];
alignas(16) State g_state;
alignas(16) unsigned char g_own_stack[8192];
void (*g_handlers[kGates])();

// --- the processor's own interrupt controller, whose timer there is

constexpr kal_uintptr kController = 0xfee00000;
constexpr unsigned kEnd = 0xb0, kOdd = 0xf0, kTimerEntry = 0x320, kFirst = 0x380, kNow = 0x390,
                   kDivide = 0x3e0;
constexpr unsigned kDeadline =
    0x6e0;  // the register that holds the counter's value to interrupt at

bool g_has_deadline;
kal_u64 g_each_second;  // of the timer, where it has none

volatile unsigned& controller(unsigned which) {
    return *machine::at<volatile unsigned>(kController + which);
}

[[noreturn]] void fault(const machine::Registers& registers) {
    static bool is_second;
    if (is_second)
        machine::failed();
    is_second = true;
    kal_u64 address;
    asm volatile("mov %%cr2, %0" : "=r"(address));
    machine::say("okal: fault ");
    machine::say_number(registers.number);
    machine::say(" error ");
    machine::say_number(registers.error);
    machine::say(" at ");
    machine::say_number(registers.rip);
    machine::say(" address ");
    machine::say_number(address);
    machine::say(" stack ");
    machine::say_number(registers.rsp);
    machine::say("\n");
    machine::failed();
}

}  // namespace

extern "C" {
extern const unsigned char okal_entries[];

void okal_interrupted(machine::Registers* registers) {
    const auto number = static_cast<unsigned>(registers->number);
    if (number < kFaults)
        fault(*registers);
    if (number == kSpurious)
        return;
    if (g_handlers[number])
        g_handlers[number]();
    controller(kEnd) = 0;
}
}

// One entry of 16 bytes for each: it puts a zero where the processor has no word for it.
asm(R"(
    .text
    .balign 16
    .globl okal_entries
okal_entries:
    .set number, 0
    .rept 256
    .balign 16
    .if number != 8 && (number < 10 || number > 14) && number != 17 && number != 21 && number != 29 && number != 30
    push $0
    .endif
    push $number
    jmp 1f
    .set number, number + 1
    .endr
1:  push %rax; push %rbx; push %rcx; push %rdx; push %rsi; push %rdi; push %rbp
    push %r8; push %r9; push %r10; push %r11; push %r12; push %r13; push %r14; push %r15
    cld
    mov %rsp, %rbx
    sub $512, %rsp
    and $-16, %rsp
    fxsave (%rsp)
    mov %rbx, %rdi
    call okal_interrupted
    fxrstor (%rsp)
    mov %rbx, %rsp
    pop %r15; pop %r14; pop %r13; pop %r12; pop %r11; pop %r10; pop %r9; pop %r8
    pop %rbp; pop %rdi; pop %rsi; pop %rdx; pop %rcx; pop %rbx; pop %rax
    add $16, %rsp
    iretq

    .globl okal_go
okal_go:
    push %rbx; push %rbp; push %r12; push %r13; push %r14; push %r15
    mov %rsp, (%rdi)
    mov %rsi, %rsp
    pop %r15; pop %r14; pop %r13; pop %r12; pop %rbp; pop %rbx
    ret
)");

void machine::begin_gates() {
    g_segments[2] = 0x00af9b000000ffff;  // the kernel's code
    g_segments[3] = 0x00cf93000000ffff;  // and its data
    const auto state = reinterpret_cast<kal_u64>(&g_state);
    g_segments[4] =
        (sizeof(State) - 1) | (state & 0xffffff) << 16 | 0x89ull << 40 | (state >> 24 & 0xff) << 56;
    g_segments[5] = state >> 32;
    g_state.others[0] = reinterpret_cast<kal_u64>(g_own_stack + sizeof g_own_stack);
    g_state.ports = sizeof(State);
    const Table segments{sizeof g_segments - 1, g_segments};
    asm volatile("lgdt %0; push $16; lea 1f(%%rip), %%rax; push %%rax; lretq; 1: mov $24, %%eax; "
                 "mov %%eax, %%ds;"
                 "mov %%eax, %%es; mov %%eax, %%ss; xor %%eax, %%eax; mov %%eax, %%fs; mov %%eax, "
                 "%%gs"
                 :
                 : "m"(segments)
                 : "rax", "memory");
    asm volatile("ltr %0" : : "r"(kTask));
    for (unsigned number = 0; number < kGates; ++number) {
        const auto entry = reinterpret_cast<kal_u64>(okal_entries) + 16 * number;
        constexpr unsigned char kInterrupt = 0x8e;
        // A stack that ran out cannot take what the processor puts on it.
        const unsigned char stack = number == 2 || number == 8 || number == 12 || number == 14;
        g_gates[number] = {static_cast<unsigned short>(entry),
                           kCode,
                           stack,
                           kInterrupt,
                           static_cast<unsigned short>(entry >> 16),
                           static_cast<unsigned>(entry >> 32),
                           0};
    }
    const Table gates{sizeof g_gates - 1, g_gates};
    asm volatile("lidt %0" : : "m"(gates));
}

void machine::on_interrupt(unsigned number, void (*handler)()) {
    g_handlers[number] = handler;
}

namespace base::processor {

void begin_interrupts() {
    // The old controllers say nothing, and this one does.
    machine::out(0x21, 0xff);
    machine::out(0xa1, 0xff);
    controller(kOdd) = 0x100 | kSpurious;
    unsigned features;
    asm volatile("cpuid" : "=c"(features) : "a"(1), "c"(0) : "rbx", "rdx");
    g_has_deadline = features >> 24 & 1;
    if (g_has_deadline) {
        controller(kTimerEntry) = 2u << 17 | kTimer;
        return;
    }
    constexpr kal_u64 kWhile = 10'000'000, kSecond = 1'000'000'000;
    constexpr unsigned kMost = ~0u;
    controller(kDivide) = 3;  // by 16
    controller(kTimerEntry) = 1u << 16 | kTimer;
    controller(kFirst) = kMost;
    const kal_u64 until = kal_time_monotonic() + kWhile;
    while (kal_time_monotonic() < until)
        asm volatile("pause");
    g_each_second = (kMost - controller(kNow)) * (kSecond / kWhile);
    controller(kTimerEntry) = kTimer;
}

void interrupt_at(kal_u64 nanoseconds) {
    constexpr kal_u64 kNever = ~kal_u64{0}, kSecond = 1'000'000'000;
    if (g_has_deadline) {
        machine::write_register(kDeadline,
                                nanoseconds == kNever ? 0 : machine::ticks_at(nanoseconds));
        return;
    }
    const kal_u64 now = kal_time_monotonic(), left = nanoseconds > now ? nanoseconds - now : 0;
    const kal_u64 count = left < kSecond ? left * g_each_second / kSecond + 1 : g_each_second;
    controller(kFirst) = nanoseconds == kNever ? 0 : static_cast<unsigned>(count);
}

void rest() {
    asm volatile("sti; hlt; cli" : : : "memory");
}

extern "C" void okal_go(kal_uintptr* from, kal_uintptr to);
extern "C" void okal_task_begins();

void go(Task& from, Task& to) {
    okal_go(&from.stack_pointer, to.stack_pointer);
}

kal_uintptr first(Task& task) {
    auto* words = reinterpret_cast<kal_u64*>(task.stack + task.stack_size);
    *--words = 0;  // as if it had been called
    *--words = reinterpret_cast<kal_u64>(okal_task_begins);
    for (int saved = 0; saved < 6; ++saved)
        *--words = 0;
    return reinterpret_cast<kal_uintptr>(words);
}

// The compiler's thread-local names lie below the address in fs, where that address is itself.
// The sizes are addresses to a compiler, which takes no address for zero, unless it may be absent.
extern "C" [[gnu::weak]] const unsigned char __tls_start[], __tls_filesz[], __tls_memsz[];
constexpr kal_uintptr kOwn = 64;

static kal_uintptr below() {
    return (reinterpret_cast<kal_uintptr>(__tls_memsz) + 63) & ~kal_uintptr{63};
}

kal_uintptr storage_size() {
    return below() + kOwn;
}

kal_uintptr storage(unsigned char* block) {
    const auto filed = reinterpret_cast<kal_uintptr>(__tls_filesz),
               size = reinterpret_cast<kal_uintptr>(__tls_memsz);
    for (kal_uintptr at = 0; at < filed; ++at)
        block[below() - size + at] = __tls_start[at];
    auto* const self = reinterpret_cast<kal_uintptr*>(block + below());
    *self = reinterpret_cast<kal_uintptr>(self);
    return *self;
}

void use_storage(kal_uintptr address) {
    constexpr unsigned kFsBase = 0xc0000100;
    machine::write_register(kFsBase, address);
}

}  // namespace base::processor
