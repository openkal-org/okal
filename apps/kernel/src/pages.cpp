module;
#include <openkal/memory.h>

module kernel.pages;
import std;
import okal;

namespace kernel {

namespace {

using okal::Size;

// Pages come from the base by 2 MiB, whose first one says which of the others are used.
constexpr Size kBlock = Size{2} << 20;
constexpr unsigned kPages = kBlock / kPage;

struct Block {
    Block* next;
    Block* before;
    std::uint16_t used;   // pages that belong to somebody
    std::uint16_t fresh;  // from here on none was given out, and all are zero
    std::uint16_t first;  // of those that were given back, by their numbers
    std::uint16_t after[kPages];
    std::uint32_t owners[kPages];
};
static_assert(sizeof(Block) <= kPage);

// Those with a page to give.
Block* g_open = nullptr;
Size g_free = 0;

Block* block_of(const std::byte* page) {
    return reinterpret_cast<Block*>(reinterpret_cast<Size>(page) & ~(kBlock - 1));
}
unsigned number_of(const std::byte* page) {
    return static_cast<unsigned>((reinterpret_cast<Size>(page) & (kBlock - 1)) / kPage);
}

void add(Block& block) {
    block.before = nullptr;
    block.next = g_open;
    if (g_open)
        g_open->before = &block;
    g_open = &block;
}
void remove(Block& block) {
    (block.before ? block.before->next : g_open) = block.next;
    if (block.next)
        block.next->before = block.before;
}

bool is_full(const Block& block) {
    return !block.first && block.fresh == kPages;
}

}  // namespace

std::byte* Pages::take() {
    if (!g_open) {
        auto* const block = static_cast<Block*>(kal_alloc(kBlock, kBlock));
        if (!block)
            return nullptr;
        block->fresh = 1;
        add(*block);
        g_free += kBlock - kPage;
    }
    Block& block = *g_open;
    unsigned number = block.first;
    std::byte* page = nullptr;
    if (number) {
        block.first = block.after[number];
        page = reinterpret_cast<std::byte*>(&block) + number * kPage;
        std::memset(page, 0, kPage);
    } else {
        number = block.fresh++;
        page = reinterpret_cast<std::byte*>(&block) + number * kPage;
    }
    block.owners[number] = 1;
    ++block.used;
    g_free -= kPage;
    if (is_full(block))
        remove(block);
    return page;
}

void Pages::share(const std::byte* page) {
    ++block_of(page)->owners[number_of(page)];
}

bool Pages::is_shared(const std::byte* page) {
    return block_of(page)->owners[number_of(page)] > 1;
}

void Pages::let_go(std::byte* page) {
    Block& block = *block_of(page);
    const unsigned number = number_of(page);
    if (--block.owners[number])
        return;
    if (is_full(block))
        add(block);
    block.after[number] = block.first;
    block.first = static_cast<std::uint16_t>(number);
    --block.used;
    g_free += kPage;
    // One that is empty is kept where it is the only one, for the next program.
    if (!block.used && (block.next || block.before)) {
        remove(block);
        g_free -= kBlock - kPage;
        kal_free(&block, kBlock, kBlock);
    }
}

Size Pages::all() {
    kal_memory_status status{};
    status.self_size = sizeof status;
    return kal_memory_info(&status) == kal_ok ? status.total_bytes : 0;
}

Size Pages::free() {
    kal_memory_status status{};
    status.self_size = sizeof status;
    return kal_memory_info(&status) == kal_ok ? status.available_bytes + g_free : 0;
}

}  // namespace kernel
