// What takes the processor out of its course: faults, the timer, devices. How it is taken out is
// openarch's; this is the controller that says which device it was, and the timer that lies in it.
module okal.base;
import mcpplibs.openarch;
import openkal.time;
import :tasks;
import :machine;

namespace {

constexpr unsigned kTimer = 32, kSpurious = 255, kNumbers = 256;
void (*g_handlers[kNumbers])();

constexpr kal_uintptr kController = 0xfee00000;
constexpr unsigned kEnd = 0xb0, kOdd = 0xf0, kTimerEntry = 0x320, kFirst = 0x380, kNow = 0x390,
                   kDivide = 0x3e0;
constexpr unsigned kDeadline =
    0x6e0;  // the register that holds the counter's value to interrupt at

bool g_has_deadline, g_came;
kal_u64 g_each_second;  // of the timer, where it has none

volatile unsigned& controller(unsigned which) {
    return *machine::at<volatile unsigned>(kController + which);
}

[[noreturn]] void fault(const arch::trap_frame& frame) {
    static bool is_second;
    if (is_second)
        machine::failed();
    is_second = true;
    machine::say("okal: fault ");
    machine::say_number(frame.cause);
    machine::say(" at ");
    machine::say_number(frame.pc);
    machine::say(" address ");
    machine::say_number(frame.addr);
    machine::say("\n");
    machine::failed();
}

void taken(arch::trap_frame* frame) {
    if (arch::kind_of(*frame) != arch::trap_kind::interrupt)
        fault(*frame);
    if (frame->cause == kSpurious)
        return;
    g_came = true;
    if (g_handlers[frame->cause])
        g_handlers[frame->cause]();
    controller(kEnd) = 0;
}

}  // namespace

void machine::begin_traps() {
    alignas(16) static unsigned char processor[16384];
    arch::set_handler(taken);
    if (arch::user_processor_bytes() > sizeof processor)
        failed();
    arch::enable_user(processor);
    arch::install_memory_attributes();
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

void taken(const arch::trap_frame& why) {
    arch::trap_frame frame = why;
    ::taken(&frame);
}

bool was_interrupted() {
    const bool came = g_came;
    g_came = false;
    return came;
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

}  // namespace base::processor
