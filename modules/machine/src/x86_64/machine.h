// What the parts of the base share on a machine with x86-64 processors.
#pragma once
#include <openkal/abort.h>
#include <openkal/memory.h>

extern "C" [[noreturn]] void okal_begin(kal_uintptr parameters);

namespace machine {

// Where all of the machine's memory is, whatever lies there.
inline constexpr kal_uintptr kDirect = 0xffff800000000000;

template <class Value = unsigned char>
Value* at(kal_uintptr physical) {
    return reinterpret_cast<Value*>(kDirect + physical);
}

inline void out(unsigned short port, unsigned char value) {
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}
inline unsigned char in(unsigned short port) {
    unsigned char value;
    asm volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
inline void write_register(unsigned number, kal_u64 value) {
    asm volatile("wrmsr"
                 :
                 : "c"(number), "a"(static_cast<unsigned>(value)),
                   "d"(static_cast<unsigned>(value >> 32)));
}
inline kal_u64 counter() {
    unsigned low, high;
    asm volatile("lfence; rdtsc" : "=a"(low), "=d"(high));
    return static_cast<kal_u64>(high) << 32 | low;
}

// The counter at a time of openkal's monotonic clock.
kal_u64 ticks_at(kal_u64 nanoseconds);

// What an interrupt found in the registers, and what it leaves in them.
struct Registers {
    kal_u64 r15, r14, r13, r12, r11, r10, r9, r8, rbp, rdi, rsi, rdx, rcx, rbx, rax;
    kal_u64 number, error, rip, cs, flags, rsp, ss;
};
// What is done at an interrupt of this number, from 33 on.
void on_interrupt(unsigned number, void (*handler)());

// Each begins with what the loader said, which lies at this address.
void begin_gates();
void begin_memory(kal_uintptr parameters);
void begin_arguments(kal_uintptr parameters);
void begin_time();

// Bytes to the serial port, for what is said before there is a driver and when nothing else works.
void say(const char* text, kal_uintptr size);
void say_number(kal_u64 value);
template <unsigned Size>
void say(const char (&text)[Size]) {
    say(text, Size - 1);
}

// The machine is turned off; or it says that its kernel failed.
[[noreturn]] void off();
[[noreturn]] void failed();

}  // namespace machine
