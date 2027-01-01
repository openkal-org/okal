// The serial port and the end of a machine (openhal, clauses 8.5 and 8.8).
module okal.base;
import openkal.abort;
import openkal.stream;
import :machine;

namespace {

constexpr unsigned short kSerial = 0x3f8, kStatus = kSerial + 5, kSleep = 0x605, kPanic = 0x505;
constexpr kal_uintptr kIn = 0, kOut = 1, kError = 2;

void put(char letter) {
    constexpr unsigned char kEmpty = 0x20;
    while (!(machine::in(kStatus)&kEmpty))
        asm volatile("pause");
    machine::out(kSerial, static_cast<unsigned char>(letter));
}

}  // namespace

void machine::say(const char* text, kal_uintptr size) {
    for (kal_uintptr at = 0; at < size; ++at) {
        if (text[at] == '\n')
            put('\r');
        put(text[at]);
    }
}

void machine::say_number(kal_u64 value) {
    say("0x");
    for (int shift = 60; shift >= 0; shift -= 4)
        if (const auto rest = value >> shift; rest || !shift)
            put("0123456789abcdef"[rest & 15]);
}

void machine::off() {
    constexpr unsigned char kOff = 1 << 5;  // sleep type 0, and do so
    out(kSleep, kOff);
    for (;;)
        asm volatile("cli; hlt");
}

void machine::failed() {
    out(kPanic, 1);
    off();
}

extern "C" {

[[noreturn]] void kal_abort(const char* text, kal_uintptr size) {
    machine::say(text, size);
    machine::say("\n");
    machine::failed();
}

[[noreturn]] void kal_exit(int status) {
    if (!status)
        machine::off();
    machine::say("okal: the program ended with ");
    machine::say_number(static_cast<unsigned>(status));
    machine::say("\n");
    machine::failed();
}

kal_stream kal_stdin(void) {
    return {kIn};
}
kal_stream kal_stdout(void) {
    return {kOut};
}
kal_stream kal_stderr(void) {
    return {kError};
}

kal_intptr kal_stream_write(kal_stream stream, const void* from, kal_uintptr size) {
    if (stream.h != kOut && stream.h != kError)
        return -kal_err_invalid;
    // Each letter takes a while there.
    for (kal_uintptr at = 0; at < size; ++at) {
        machine::say(static_cast<const char*>(from) + at, 1);
        base::give_way();
    }
    return static_cast<kal_intptr>(size);
}

kal_intptr kal_stream_read(kal_stream stream, void* to, kal_uintptr size) {
    if (stream.h != kIn)
        return -kal_err_invalid;
    if (!size)
        return 0;
    constexpr unsigned char kThere = 1;
    while (!(machine::in(kStatus)&kThere))
        asm volatile("pause");
    auto* const letters = static_cast<unsigned char*>(to);
    kal_uintptr count = 0;
    while (count < size && machine::in(kStatus)&kThere)
        letters[count++] = machine::in(kSerial);
    return static_cast<kal_intptr>(count);
}

int kal_stream_flush(kal_stream stream) {
    return stream.h <= kError ? kal_ok : kal_err_invalid;
}

kal_uintptr kal_stream_props(kal_stream stream) {
    return stream.h <= kError ? kal::stream_prop::interactive.bits : 0;
}

}  // extern "C"
