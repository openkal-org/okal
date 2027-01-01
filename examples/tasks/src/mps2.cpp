// ARM's MPS2 board with a Cortex-M3, as QEMU has it: what is outside the processor.
import mcpplibs.openarch;
import openkal.types;
import okal.alone;
import okal.tasks;

extern "C" {
extern unsigned stack_end[], bss_begin[], bss_end[], data_begin[], data_end[], data_from[];
void openarch_cm_pendsv();
}

namespace {

using okal::tasks::Time;

// The processor's own timer, which counts down from a value of 24 bits; the board gives it 25 MHz.
volatile unsigned* const kTimer = reinterpret_cast<unsigned*>(0xe000e010);
constexpr unsigned kEach = 40;  // nanoseconds
constexpr unsigned kTick = 1'000'000 / kEach;
volatile unsigned g_ticks;

int asks_host(int operation, const void* argument) {
    register int number asm("r0") = operation;
    register const void* what asm("r1") = argument;
    asm volatile("bkpt 0xab" : "+r"(number) : "r"(what) : "memory");
    return number;
}

void begins() {
    for (unsigned *to = data_begin, *from = data_from; to != data_end;)
        *to++ = *from++;
    for (unsigned* at = bss_begin; at != bss_end;)
        *at++ = 0;
    // The switch of tasks comes after all other interrupts.
    *reinterpret_cast<volatile unsigned*>(0xe000ed20) |= 0xffu << 16;
    kTimer[1] = kTick - 1;
    kTimer[2] = 0;
    kTimer[0] = 7;
    okal::alone::begin();
}
void ticks() {
    g_ticks = g_ticks + 1;
    static arch::trap_frame frame;
    okal::alone::interrupted(frame);
}
void fails() {
    okal::board::end(1, "a fault\n", 8);
}

using Handler = void (*)();
[[gnu::section(".vectors"),
  gnu::used]] const Handler kHandlers[] = {reinterpret_cast<Handler>(stack_end),
                                           begins,
                                           fails,
                                           fails,
                                           fails,
                                           fails,
                                           fails,
                                           nullptr,
                                           nullptr,
                                           nullptr,
                                           nullptr,
                                           fails,
                                           nullptr,
                                           nullptr,
                                           openarch_cm_pendsv,
                                           ticks};

}  // namespace

void say(const char* text) {
    asks_host(4, text);
}

Time okal::board::now() {
    for (;;) {
        const unsigned ticks = g_ticks, left = kTimer[2];
        if (ticks == g_ticks)
            return Time{ticks} * 1'000'000 + (kTick - 1 - left) * kEach;
    }
}
void okal::board::interrupt_at(Time) {}  // one comes each millisecond
void okal::board::interrupt_taken() {}
[[noreturn]] void okal::board::end(int status, const char* why, kal_uintptr) {
    if (why)
        say(why);
    const unsigned what[] = {0x20026, static_cast<unsigned>(status)};
    asks_host(0x20, what);
    for (;;) {}
}
