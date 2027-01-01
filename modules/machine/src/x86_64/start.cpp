// A machine's first instructions, and what its loader finds in the file (Linux's 64-bit boot
// protocol; openhal, clause 8.2).
//
// The loader has the processor in long mode, with the first 4 GiB at their own addresses and the
// boot parameters' address in rsi. The kernel is linked for the top of the addresses, so the first
// thing is to have it there. All memory is at `kDirect' as well, where the kernel finds what has
// only a physical address.
#include "machine.h"

asm(R"(
    .section .okal.header, "a"
    .org 0x1f1
    .byte 7                         # sectors before the kernel, besides the first
    .org 0x1fe
    .word 0xaa55
    .byte 0xeb, 0x66                # the header ends behind 0x268
    .ascii "HdrS"
    .word 0x020f                    # the protocol
    .org 0x211
    .byte 1                         # the kernel lies above the first megabyte
    .org 0x214
    .long 0x200000
    .org 0x22c
    .long 0x7fffffff
    .long 0x200000                  # its alignment
    .byte 0, 21
    .word 1                         # it has a 64-bit entry
    .long 2047                      # of the command line
    .org 0x258
    .quad OKAL_AT
    .long __okal_size

    .section .okal.start, "ax"
    .globl okal_entry
    .org 0x200
okal_entry:
    cli
    mov %rsi, %rbx
    # What is zero in the program's file is not in it.
    lea okal_bss_at, %rdi
    lea okal_bss_end_at, %rcx
    sub %rdi, %rcx
    xor %eax, %eax
    rep stosb
    # Four tables for 4 GiB in pages of 2 MiB, which three places lead to.
    lea okal_tables_at, %rdi
    lea 0x3000(%rdi), %rdx
    mov $0x83, %eax
    xor %ecx, %ecx
1:  mov %rax, (%rdx, %rcx, 8)
    add $0x200000, %rax
    inc %ecx
    cmp $2048, %ecx
    jne 1b
    lea 3(%rdx), %rax
    xor %ecx, %ecx
2:  mov %rax, 0x1000(%rdi, %rcx, 8)
    add $0x1000, %rax
    inc %ecx
    cmp $4, %ecx
    jne 2b
    lea 3(%rdx), %rax
    mov %rax, 0x2000 + 510 * 8(%rdi)
    lea 0x1003(%rdi), %rax
    mov %rax, (%rdi)
    mov %rax, 256 * 8(%rdi)
    lea 0x2003(%rdi), %rax
    mov %rax, 511 * 8(%rdi)
    mov %rdi, %cr3
    # Numbers of 128 bits are used by what a compiler writes.
    mov %cr0, %rax
    and $~4, %eax
    or $2, %eax
    mov %rax, %cr0
    mov %cr4, %rax
    or $0x600, %eax
    mov %rax, %cr4
    movabs $3f, %rax
    jmp *%rax

    .text
3:  lea okal_stack_end(%rip), %rsp
    movabs $okal_tables, %rax
    movq $0, (%rax)                 # nothing lies at its own address any more
    mov %cr3, %rax
    mov %rax, %cr3
    xor %ebp, %ebp
    mov %rbx, %rdi
    call okal_begin
    ud2

    .bss
    .balign 4096
    .globl okal_tables
okal_tables:
    .skip 0x7000
    .balign 16
okal_stack:
    .skip 0x40000
    .globl okal_stack_end
okal_stack_end:
    .text
)");

int main(int, char**, char**);
extern "C" {
[[gnu::weak]] int __libc_start_main(int (*)(int, char**, char**), int, char**, void (*)(),
                                    void (*)(), void (*)());
extern const unsigned char __tls_start[], __tls_filesz[], __tls_memsz[];
void* __dso_handle = &__dso_handle;
}

namespace {

// What the compiler's thread-local names are relative to: the block lies below the address in fs,
// where that address is itself.
void begin_thread_storage() {
    const auto filed = reinterpret_cast<kal_uintptr>(__tls_filesz),
               size = reinterpret_cast<kal_uintptr>(__tls_memsz);
    constexpr kal_uintptr kAlign = 64, kOwn = 64;
    const kal_uintptr below = (size + kAlign - 1) & ~(kAlign - 1);
    auto* const block = static_cast<unsigned char*>(kal_alloc(below + kOwn, kAlign));
    if (!block)
        kal_abort("okal: no memory for the first thread", 36);
    for (kal_uintptr at = 0; at < below + kOwn; ++at)
        block[at] = 0;
    for (kal_uintptr at = 0; at < filed; ++at)
        block[below - size + at] = __tls_start[at];
    auto* const self = reinterpret_cast<kal_uintptr*>(block + below);
    *self = reinterpret_cast<kal_uintptr>(self);
    constexpr unsigned kFsBase = 0xc0000100;
    machine::write_register(kFsBase, *self);
}

}  // namespace

extern "C" [[noreturn]] void okal_begin(kal_uintptr parameters) {
    machine::begin_faults();
    machine::begin_memory(parameters);
    machine::begin_arguments(parameters);
    machine::begin_time();
    begin_thread_storage();
    static char* nothing[] = {nullptr};
    if (__libc_start_main)
        __libc_start_main(main, 0, nothing, nullptr, nullptr, nullptr);
    kal_exit(main(0, nothing, nothing));
}
