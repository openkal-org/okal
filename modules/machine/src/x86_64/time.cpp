// openkal.time by the processor's counter, whose rate the timer chip tells, and the clock with the
// date.
#include <openkal/time.h>

#include "machine.h"

namespace {

constexpr kal_u64 kSecond = 1'000'000'000;
kal_u64 g_first, g_each_second = 1, g_wall;

unsigned char clock(unsigned char which) {
    machine::out(0x70, which);
    const unsigned char value = machine::in(0x71);
    return static_cast<unsigned char>((value >> 4) * 10 + (value & 15));
}

// Days from the first of March of the year 0, and from there to 1970.
constexpr kal_u64 days(kal_u64 year, kal_u64 month, kal_u64 day) {
    if (month <= 2)
        --year, month += 12;
    return 365 * year + year / 4 - year / 100 + year / 400 + (153 * (month - 3) + 2) / 5 + day - 1 -
           719468;
}

}  // namespace

void machine::begin_time() {
    // Channel 2 counts down once, at its known rate, and its output is read at a port.
    constexpr unsigned kRate = 1193182, kCount = kRate / 50;
    constexpr unsigned short kChannel = 0x42, kMode = 0x43, kGate = 0x61;
    out(kGate, static_cast<unsigned char>((in(kGate) & ~2) | 1));
    out(kMode, 0xb0);
    out(kChannel, kCount & 0xff);
    out(kChannel, kCount >> 8);
    const kal_u64 begun = counter();
    while (!(in(kGate) & 0x20))
        asm volatile("pause");
    g_first = counter();
    g_each_second = (g_first - begun) * kRate / kCount;
    const kal_u64 year = clock(0x32) * 100ull + clock(9);
    g_wall = (days(year, clock(8), clock(7)) * 86400 + clock(4) * 3600ull + clock(2) * 60ull +
              clock(0)) *
             kSecond;
}

extern "C" {

kal_duration kal_time_monotonic(void) {
    const kal_u64 ticks = machine::counter() - g_first;
    return ticks / g_each_second * kSecond + ticks % g_each_second * kSecond / g_each_second + 1;
}
kal_duration kal_time_wall(void) {
    return g_wall + kal_time_monotonic();
}
kal_duration kal_time_monotonic_granularity(void) {
    return 1;
}
void kal_time_sleep(kal_duration nanoseconds) {
    const kal_duration until = kal_time_monotonic() + nanoseconds;
    while (kal_time_monotonic() < until)
        asm volatile("pause");
}

}  // extern "C"
