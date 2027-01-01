// QEMU's machine `virt' with RISC-V processors: what is outside the processor.
import mcpplibs.openarch;
import openkal.types;
import okal.alone;
import okal.tasks;

namespace {

using okal::tasks::Time;

volatile unsigned char* const kLine = reinterpret_cast<unsigned char*>(0x10000000);
volatile unsigned* const kPower = reinterpret_cast<unsigned*>(0x100000);
volatile kal_u64* const kClock = reinterpret_cast<kal_u64*>(0x0200bff8);
volatile kal_u64* const kAlarm = reinterpret_cast<kal_u64*>(0x02004000);
constexpr unsigned kEach = 100;  // nanoseconds

}  // namespace

extern "C" [[gnu::used]] void begins() {
    *kAlarm = ~kal_u64{0};
    asm volatile("csrs mie, %0" : : "r"(1 << 7));
    okal::alone::begin();
}
asm(R"(
  .section .text.first, "ax"
  .globl _start
_start:
  la sp, stack_end
  la a0, bss_begin
  la a1, bss_end
1:sd zero, 0(a0)
  addi a0, a0, 8
  bltu a0, a1, 1b
  call begins
)");

void say(const char* text) {
    while (*text)
        *kLine = static_cast<unsigned char>(*text++);
}

Time okal::board::now() {
    return *kClock * kEach;
}
void okal::board::interrupt_at(Time at) {
    *kAlarm = at == okal::tasks::kNever ? at : at / kEach + 1;
}
void okal::board::interrupt_taken() {
    *kAlarm = ~kal_u64{0};
}
[[noreturn]] void okal::board::end(int status, const char* why, kal_uintptr) {
    if (why)
        say(why);
    *kPower = status ? 0x3333 | static_cast<unsigned>(status) << 16 : 0x5555;
    for (;;) {}
}
