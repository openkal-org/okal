module kernel.heap;
import okal.base;
import okal.library;
import openkal.abort;
import openkal.memory;

namespace kernel {

namespace {

// Blocks of 16 to 1024 bytes, each size twice the one before, lie in pages of their own, at
// multiples of their size; what is larger is whole pages. So what begins a page is one of these.
constexpr std::size_t kPage = 4096, kLeast = 16, kMost = 1024;
constexpr unsigned kSizes = 7;
// What is kept: so many runs of so many bytes.
constexpr std::size_t kKept = 16, kRun = 65536;

struct Free {
    Free* next;
};

// At the beginning of a page of blocks, in the place of the first of them. Those with a free block
// are in a list.
struct Sheet {
    Sheet* next;
    Sheet* before;
    Free* free;
    std::uint32_t used;
    std::uint32_t kind;
};
Sheet* g_open[kSizes];

Free* g_kept;
std::size_t g_kept_count;

void push(Free*& to, void* at) {
    to = ::new (at) Free{to};
}
void* pop(Free*& from) {
    Free* const one = from;
    if (one)
        from = one->next;
    return one;
}

void open(Sheet& sheet) {
    Sheet*& first = g_open[sheet.kind];
    sheet.before = nullptr;
    sheet.next = first;
    if (first)
        first->before = &sheet;
    first = &sheet;
}
void close(Sheet& sheet) {
    (sheet.before ? sheet.before->next : g_open[sheet.kind]) = sheet.next;
    if (sheet.next)
        sheet.next->before = sheet.before;
}

// Whole pages. Null where there are none that are not kept, and `may_fail'.
void* pages(std::size_t size, std::size_t align, bool may_fail) {
    size = (size + kPage - 1) / kPage * kPage;
    void* at = kal_alloc(size, std::max(align, kPage));
    if (!at && !may_fail && size <= kRun && (at = pop(g_kept))) {
        --g_kept_count;
        if (size < kRun)
            kal_free(static_cast<std::byte*>(at) + size, kRun - size, kPage);
    }
    if (at)
        heap::of_page(at) = static_cast<std::uint32_t>(size / kPage);
    else if (!may_fail)
        heap::fail();
    return at;
}

void* take(std::size_t size, std::size_t align, bool may_fail) {
    if (may_fail && heap::is_short())
        return nullptr;
    size = std::max({size, align, kLeast});
    if (size > kMost)
        return pages(size, align, may_fail);
    const unsigned kind = std::bit_width((size - 1) / kLeast);
    if (!g_open[kind]) {
        void* const at = pages(kPage, kPage, may_fail);
        if (!at)
            return nullptr;
        auto* const made = ::new (at) Sheet{.kind = kind};
        const std::size_t each = kLeast << kind;
        for (std::size_t from = kPage - each; from >= sizeof(Sheet); from -= each)
            push(made->free, static_cast<std::byte*>(at) + from);
        open(*made);
    }
    Sheet& sheet = *g_open[kind];
    void* const at = pop(sheet.free);
    ++sheet.used;
    if (!sheet.free)
        close(sheet);
    return at;
}

void give(void* at) {
    if (!at)
        return;
    const auto within = reinterpret_cast<std::uintptr_t>(at) % kPage;
    if (!within)
        return kal_free(at, heap::of_page(at) * kPage, kPage);
    auto& sheet = *reinterpret_cast<Sheet*>(static_cast<std::byte*>(at) - within);
    if (!sheet.free)
        open(sheet);
    push(sheet.free, at);
    // The last of its size stays, for what comes next.
    if (--sheet.used || (!sheet.before && !sheet.next))
        return;
    close(sheet);
    kal_free(&sheet, kPage, kPage);
}

}  // namespace

std::uint32_t& heap::of_page(const void* page) {
    static auto* const all = static_cast<std::uint32_t*>(
        kal_alloc(base::memory_end() / kPage * sizeof(std::uint32_t), kPage));
    return all[base::physical(page) / kPage];
}

void heap::fail() {
    constexpr std::string_view kText = "okal: the kernel has no memory left";
    kal_abort(kText.data(), kText.size());
}

bool heap::is_short() {
    for (; g_kept_count < kKept; ++g_kept_count) {
        void* const run = kal_alloc(kRun, kPage);
        if (!run)
            return true;
        push(g_kept, run);
    }
    return false;
}

}  // namespace kernel

using Size = std::size_t;
using Align = std::align_val_t;
using Nothrow = std::nothrow_t;
constexpr Size kUsual = 16;

// Of no module, as the library declares them.
extern "C++" {
void* operator new(Size size) {
    return kernel::take(size, kUsual, false);
}
void* operator new[](Size size) {
    return kernel::take(size, kUsual, false);
}
void* operator new(Size size, Align align) {
    return kernel::take(size, static_cast<Size>(align), false);
}
void* operator new[](Size size, Align align) {
    return kernel::take(size, static_cast<Size>(align), false);
}
void* operator new(Size size, const Nothrow&) noexcept {
    return kernel::take(size, kUsual, true);
}
void* operator new[](Size size, const Nothrow&) noexcept {
    return kernel::take(size, kUsual, true);
}
void* operator new(Size size, Align align, const Nothrow&) noexcept {
    return kernel::take(size, static_cast<Size>(align), true);
}
void operator delete(void* at) noexcept {
    kernel::give(at);
}
void operator delete[](void* at) noexcept {
    kernel::give(at);
}
void operator delete(void* at, Size) noexcept {
    kernel::give(at);
}
void operator delete[](void* at, Size) noexcept {
    kernel::give(at);
}
void operator delete(void* at, Align) noexcept {
    kernel::give(at);
}
void operator delete[](void* at, Align) noexcept {
    kernel::give(at);
}
void operator delete(void* at, Size, Align) noexcept {
    kernel::give(at);
}
void operator delete[](void* at, Size, Align) noexcept {
    kernel::give(at);
}
}  // extern "C++"

// What a class has for a function it does not define.
extern "C" [[noreturn]] void __cxa_pure_virtual() {
    constexpr std::string_view kText = "okal: a function that nobody defined was called";
    kal_abort(kText.data(), kText.size());
}
