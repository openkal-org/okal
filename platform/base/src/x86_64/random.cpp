// openkal.random by the processor's own source.
module okal.base;
import openkal.abort;
import openkal.random;
import openkal.types;
import :machine;

void machine::begin_random() {
    unsigned features;
    asm volatile("cpuid" : "=c"(features) : "a"(1), "c"(0) : "rbx", "rdx");
    if (!(features >> 30 & 1))
        kal_abort("okal: this processor has no source of random numbers", 52);
}

namespace {

bool draw(kal_u64& value) {
    // It may have none for a moment, where others draw much from it.
    constexpr int kTries = 1000;
    for (int tried = 0; tried < kTries; ++tried) {
        unsigned char is_there;
        asm volatile("rdrand %0; setc %1" : "=r"(value), "=qm"(is_there) : : "cc");
        if (is_there)
            return true;
        asm volatile("pause");
    }
    return false;
}

}  // namespace

extern "C" int kal_random_fill(void* to, kal_uintptr size) {
    auto* const bytes = static_cast<unsigned char*>(to);
    for (kal_uintptr at = 0; at < size;) {
        kal_u64 value = 0;
        if (!draw(value))
            return kal_err_again;
        for (unsigned left = 8; left && at < size; --left, value >>= 8)
            bytes[at++] = static_cast<unsigned char>(value);
    }
    return kal_ok;
}
