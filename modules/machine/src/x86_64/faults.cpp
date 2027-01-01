// What a processor does where an instruction cannot be carried out: it is said, and the machine
// ends.
#include "machine.h"

namespace {

constexpr unsigned kFaults = 32;
constexpr unsigned short kCode = 16, kTask = 32;

struct Registers {
    kal_u64 r15, r14, r13, r12, r11, r10, r9, r8, rbp, rdi, rsi, rdx, rcx, rbx, rax;
    kal_u64 number, error, rip, cs, flags, rsp, ss;
};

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

alignas(16) kal_u64 g_segments[6];
alignas(16) Gate g_gates[256];
alignas(16) State g_state;
alignas(16) unsigned char g_own_stack[8192];

struct [[gnu::packed]] Table {
    unsigned short last;
    const void* at;
};

}  // namespace

extern "C" {
extern const unsigned char okal_fault_entries[];

[[noreturn]] void okal_fault(const Registers* registers) {
    static bool is_second;
    if (is_second)
        machine::failed();
    is_second = true;
    kal_u64 address;
    asm volatile("mov %%cr2, %0" : "=r"(address));
    machine::say("okal: fault ");
    machine::say_number(registers->number);
    machine::say(" error ");
    machine::say_number(registers->error);
    machine::say(" at ");
    machine::say_number(registers->rip);
    machine::say(" address ");
    machine::say_number(address);
    machine::say(" stack ");
    machine::say_number(registers->rsp);
    machine::say("\n");
    machine::failed();
}
}

// One entry of 16 bytes for each fault: it puts a zero where the processor has no word for it.
asm(R"(
    .text
    .balign 16
    .globl okal_fault_entries
okal_fault_entries:
    .set number, 0
    .rept 32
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
    mov %rsp, %rdi
    and $-16, %rsp
    call okal_fault
    ud2
)");

void machine::begin_faults() {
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
                 "mov %%eax, %%ds; mov %%eax, %%es;"
                 "mov %%eax, %%ss; xor %%eax, %%eax; mov %%eax, %%fs; mov %%eax, %%gs"
                 :
                 : "m"(segments)
                 : "rax", "memory");
    asm volatile("ltr %0" : : "r"(kTask));
    for (unsigned number = 0; number < kFaults; ++number) {
        const auto entry = reinterpret_cast<kal_u64>(okal_fault_entries) + 16 * number;
        constexpr unsigned char kInterrupt = 0x8e;
        // A stack that ran out cannot take what the processor puts on it.
        const unsigned char stack = number == 8 || number == 12 || number == 14;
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
