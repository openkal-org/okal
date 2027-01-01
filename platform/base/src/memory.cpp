// openkal.memory over the machine's memory, by pages. What is free lies in blocks of 1, 2, 4 and so
// on pages, each at a multiple of its size and in a list of its size; two that are halves of a
// larger one become it.
//
// After a while single pages that somebody has are everywhere, and there is no long block between
// them. What is asked for then is gathered: pages that lie anywhere are mapped to lie in one piece.
module okal.base;
import mcpplibs.openarch;
import openkal.abort;
import openkal.memory;
import openkal.types;
import :tasks;

namespace {

constexpr kal_uintptr kUnit = 4096;
constexpr unsigned kOrders = 20;  // the largest block has 2 GiB

struct Free {
    Free* next;
    Free* before;
};
Free* g_free[kOrders];
kal_uintptr g_all, g_available;

// For each page from the first address on: one more than the order of the free block that begins
// there, or 0.
unsigned char* g_begins;
kal_uintptr g_first, g_pages;

struct Range {
    kal_uintptr begin, end;
};
Range g_ranges[64];
unsigned g_count;

kal_uintptr page_of(const void* at) {
    return (reinterpret_cast<kal_uintptr>(at) - g_first) / kUnit;
}
void* address(kal_uintptr page) {
    return reinterpret_cast<void*>(g_first + page * kUnit);
}

constexpr kal_uintptr pages(kal_uintptr size) {
    return size / kUnit + (size % kUnit != 0);
}

void push(kal_uintptr page, unsigned order) {
    auto* const block = static_cast<Free*>(address(page));
    *block = {g_free[order], nullptr};
    if (block->next)
        block->next->before = block;
    g_free[order] = block;
    g_begins[page] = static_cast<unsigned char>(order + 1);
}
void remove(kal_uintptr page, unsigned order) {
    auto* const block = static_cast<Free*>(address(page));
    (block->before ? block->before->next : g_free[order]) = block->next;
    if (block->next)
        block->next->before = block->before;
    g_begins[page] = 0;
}

void put(kal_uintptr page, unsigned order) {
    for (; order + 1 < kOrders; ++order) {
        const kal_uintptr size = kal_uintptr{1} << order, other = page ^ size;
        if (other >= g_pages || g_begins[other] != order + 1)
            break;
        remove(other, order);
        page &= ~size;
    }
    push(page, order);
}

// The pages from one to another, which are any number, as the largest blocks they make.
void put_all(kal_uintptr page, kal_uintptr end) {
    g_available += (end - page) * kUnit;
    while (page < end) {
        unsigned order = 0;
        while (order + 1 < kOrders && !(page & kal_uintptr{1} << order) &&
               page + (kal_uintptr{2} << order) <= end)
            ++order;
        put(page, order);
        page += kal_uintptr{1} << order;
    }
}

// So many pages that lie behind one another, at a multiple of `units' pages; or null.
unsigned char* take(kal_uintptr count, kal_uintptr units) {
    unsigned order = 0;
    while (order < kOrders && (kal_uintptr{1} << order < count || kal_uintptr{1} << order < units))
        ++order;
    unsigned from = order;
    while (from < kOrders && !g_free[from])
        ++from;
    if (from >= kOrders)
        return nullptr;
    auto* const at = reinterpret_cast<unsigned char*>(g_free[from]);
    const kal_uintptr page = page_of(at);
    remove(page, from);
    while (from > order)
        push(page + (kal_uintptr{1} << --from), from);
    g_available -= kUnit << order;
    // What is more than was asked for goes back.
    put_all(page + count, page + (kal_uintptr{1} << order));
    // What is given out reads as zero.
    auto* const words = reinterpret_cast<kal_u64*>(at);
    for (kal_uintptr word = 0; word < count * (kUnit / sizeof(kal_u64)); ++word)
        words[word] = 0;
    return at;
}

// --- gathered pages

// Every page has a place of this size among the addresses from `kGathered' on, for a piece whose
// first page it is: nobody has to look for one that is free. The last page of a place is left out,
// so whoever runs beyond a piece, in either direction, meets nothing. The kernel's half of the
// addresses has places for the pages of 90 GiB.
constexpr kal_uintptr kPlace = kal_uintptr{2} << 20, kLongest = kPlace - kUnit;

bool is_gathered(const void* at) {
    return reinterpret_cast<kal_uintptr>(at) - base::kGathered < g_pages * kPlace;
}

// The entry for an address of a gathered page, and the table it is in.
struct Entry {
    kal_u64* table;
    kal_u64* leads;  // the entry that leads to that table
    unsigned at;
};
// Without tables where there is no memory for them.
Entry entry(kal_uintptr address) {
    auto* table = reinterpret_cast<kal_u64*>(base::at_physical(arch::current_space()));
    kal_u64* leads = nullptr;
    for (int level = arch::space_levels() - 1;; --level) {
        const auto at = static_cast<unsigned>(address >> (12 + 9 * level) & 511);
        if (!level)
            return {table, leads, at};
        leads = &table[at];
        if (!arch::is_valid({*leads})) {
            const unsigned char* const made = take(1, 1);
            if (!made)
                return {};
            *leads = arch::make_table(base::physical(made)).bits;
        }
        table = reinterpret_cast<kal_u64*>(base::at_physical(arch::phys_of({*leads})));
    }
}

void scatter_pages(unsigned char* piece, kal_uintptr count) {
    for (kal_uintptr page = 0; page < count; ++page) {
        const auto address = reinterpret_cast<kal_uintptr>(piece + page * kUnit);
        const Entry here = entry(address);
        const kal_uintptr own = page_of(base::at_physical(arch::phys_of({here.table[here.at]})));
        here.table[here.at] = 0;
        arch::forget(address);
        put_all(own, own + 1);
        // A table that leads to nothing goes as well.
        if (page + 1 < count && here.at != 511)
            continue;
        bool is_used = false;
        for (unsigned at = 0; at < 512 && !is_used; ++at)
            is_used = here.table[at];
        if (!is_used) {
            *here.leads = 0;
            arch::forget(address);
            const kal_uintptr table = page_of(here.table);
            put_all(table, table + 1);
        }
    }
}

}  // namespace

void base::add_memory(kal_uintptr begin, kal_uintptr end) {
    begin = (begin + kUnit - 1) & ~(kUnit - 1), end &= ~(kUnit - 1);
    if (begin < end && g_count < sizeof g_ranges / sizeof *g_ranges)
        g_ranges[g_count++] = {begin, end};
}

void base::begin_memory(kal_uintptr first) {
    g_first = first;
    for (unsigned at = 0; at < g_count; ++at)
        if (const kal_uintptr last = (g_ranges[at].end - first) / kUnit; last > g_pages)
            g_pages = last;
    const kal_uintptr size = pages(g_pages) * kUnit;
    for (unsigned at = 0; at < g_count && !g_begins; ++at)
        if (g_ranges[at].end - g_ranges[at].begin >= size) {
            g_begins = reinterpret_cast<unsigned char*>(g_ranges[at].begin);
            g_ranges[at].begin += size;
        }
    for (kal_uintptr page = 0; page < g_pages; ++page)
        g_begins[page] = 0;
    for (unsigned at = 0; at < g_count; ++at) {
        g_all += g_ranges[at].end - g_ranges[at].begin;
        put_all((g_ranges[at].begin - first) / kUnit, (g_ranges[at].end - first) / kUnit);
    }
    // Every space made from now on begins with what the highest table has for the kernel, so the
    // tables below it for all places are there before.
    constexpr kal_uintptr kSpan = kal_uintptr{512} << 30;
    for (kal_uintptr at = 0; at < g_pages * kPlace; at += kSpan)
        if (!entry(kGathered + at).table)
            kal_abort("okal: no memory for the first tables", 36);
}

void* base::gather(kal_uintptr size) {
    const kal_uintptr count = pages(size);
    if (!count || size > kLongest || size > g_available)
        return nullptr;
    unsigned char* piece = nullptr;
    for (kal_uintptr page = 0; page < count; ++page) {
        unsigned char* const own = take(1, 1);
        if (own && !piece)
            piece = reinterpret_cast<unsigned char*>(kGathered + page_of(own) * kPlace);
        const auto address = reinterpret_cast<kal_uintptr>(piece + page * kUnit);
        const Entry here = own ? entry(address) : Entry{};
        if (!here.table) {
            if (own)
                put_all(page_of(own), page_of(own) + 1);
            if (page)
                scatter_pages(piece, page);
            return nullptr;
        }
        here.table[here.at] =
            arch::make_leaf(physical(own), arch::perm::read_write, arch::memory_type::normal, false)
                .bits;
        arch::forget(address);
    }
    return piece;
}

void base::scatter(void* at, kal_uintptr size) {
    if (at)
        scatter_pages(static_cast<unsigned char*>(at), pages(size));
}

unsigned char* base::at_physical(kal_u64 address) {
    return reinterpret_cast<unsigned char*>(g_first + address);
}

kal_u64 base::physical(const void* at) {
    const auto address = reinterpret_cast<kal_uintptr>(at);
    if (!is_gathered(at))
        return address - g_first;
    const Entry here = entry(address);
    return arch::phys_of({here.table[here.at]}) + address % kUnit;
}

kal_u64 base::memory_end() {
    return g_pages * kUnit;
}

extern "C" {

kal_uintptr kal_memory_granularity(void) {
    return kUnit;
}

void* kal_alloc(kal_uintptr size, kal_uintptr align) {
    if (size > g_available || align > g_all)
        return nullptr;
    void* const at = take(size ? pages(size) : 1, pages(align));
    return at || align > kPlace ? at : base::gather(size);
}

void kal_free(void* at, kal_uintptr size, kal_uintptr) {
    if (is_gathered(at))
        base::scatter(at, size);
    else if (at)
        put_all(page_of(at), page_of(at) + (size ? pages(size) : 1));
}

int kal_memory_info(kal_memory_status* out) {
    if (!out || out->self_size < 2 * sizeof(kal_u32))
        return kal_err_invalid;
    out->present = 0;
    if (out->self_size >= 2 * sizeof(kal_u32) + sizeof(kal_u64))
        out->total_bytes = g_all, out->present |= kal::mstatus::total;
    if (out->self_size >= 2 * sizeof(kal_u32) + 2 * sizeof(kal_u64))
        out->available_bytes = g_available, out->present |= kal::mstatus::available;
    return kal_ok;
}

}  // extern "C"
