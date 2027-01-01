// Where a compiler has a task's thread-local names: below the address in the processor's pointer to
// them, where that address is itself.
module okal.base;
import :tasks;

#if !defined(__x86_64__)
#error "the other processors' compilers have them above it, which is not written yet"
#endif

// The sizes are addresses to a compiler, which takes no address for zero, unless it may be absent.
extern "C" [[gnu::weak]] const unsigned char __tls_start[], __tls_filesz[], __tls_memsz[];

namespace {

constexpr kal_uintptr kOwn = 64;

kal_uintptr below() {
    return (reinterpret_cast<kal_uintptr>(__tls_memsz) + 63) & ~kal_uintptr{63};
}

}  // namespace

kal_uintptr base::storage_size() {
    return below() + kOwn;
}

void* base::storage(unsigned char* block) {
    const auto filed = reinterpret_cast<kal_uintptr>(__tls_filesz),
               size = reinterpret_cast<kal_uintptr>(__tls_memsz);
    for (kal_uintptr at = 0; at < filed; ++at)
        block[below() - size + at] = __tls_start[at];
    auto* const self = reinterpret_cast<void**>(block + below());
    return *self = self;
}
