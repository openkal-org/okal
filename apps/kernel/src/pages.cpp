module kernel.pages;
import kernel.heap;
import okal;
import okal.base;
import okal.library;
import openkal.memory;

namespace kernel {

using okal::Size;

std::byte* Pages::take() {
    // The kernel's own part comes first.
    auto* const page =
        heap::is_short() ? nullptr : static_cast<std::byte*>(kal_alloc(kPage, kPage));
    if (page)
        heap::of_page(page) = 1;
    return page;
}

void Pages::share(const std::byte* page) {
    ++heap::of_page(page);
}

bool Pages::is_shared(const std::byte* page) {
    return heap::of_page(page) > 1;
}

void Pages::let_go(std::byte* page) {
    if (!--heap::of_page(page))
        kal_free(page, kPage, kPage);
}

namespace {

kal_memory_status status() {
    kal_memory_status now{};
    now.self_size = sizeof now;
    kal_memory_info(&now);
    return now;
}

}  // namespace

Size Pages::all() {
    return status().total_bytes;
}

Size Pages::free() {
    // What the kernel keeps for itself is none of it, nor are the tables that lead to the pages.
    const Size free = heap::is_short() ? 0 : status().available_bytes,
               tables = free / 512 + 8 * kPage;
    return free > tables ? free - tables : 0;
}

}  // namespace kernel
