// openkal.memory over ranges of the machine's memory: those that are free are in a list by their
// addresses, each of which lies in the range itself.
#include "memory.h"

#include <openkal/memory.h>

namespace {

struct Range {
    kal_uintptr size;
    Range* next;
};
constexpr kal_uintptr kUnit = 4096;

Range* g_first;
kal_uintptr g_all, g_free;

kal_uintptr address(const Range* range) {
    return reinterpret_cast<kal_uintptr>(range);
}

constexpr kal_uintptr up(kal_uintptr value, kal_uintptr to) {
    return (value + to - 1) & ~(to - 1);
}

void put(kal_uintptr begin, kal_uintptr size) {
    Range** link = &g_first;
    Range* before = nullptr;
    while (*link && address(*link) < begin)
        before = *link, link = &(*link)->next;
    auto* range = reinterpret_cast<Range*>(begin);
    *range = {size, *link};
    *link = range;
    if (range->next && begin + size == address(range->next))
        *range = {size + range->next->size, range->next->next};
    if (before && address(before) + before->size == begin)
        *before = {before->size + range->size, range->next};
    g_free += size;
}

}  // namespace

void base::add_memory(kal_uintptr begin, kal_uintptr end) {
    begin = up(begin, kUnit), end &= ~(kUnit - 1);
    if (begin >= end)
        return;
    g_all += end - begin;
    put(begin, end - begin);
}

extern "C" {

kal_uintptr kal_memory_granularity(void) {
    return kUnit;
}

void* kal_alloc(kal_uintptr size, kal_uintptr align) {
    if (size > g_all || align > g_all)
        return nullptr;
    size = up(size ? size : 1, kUnit);
    if (align < kUnit)
        align = kUnit;
    for (Range** link = &g_first; *link; link = &(*link)->next) {
        Range* const range = *link;
        const kal_uintptr begin = address(range), end = begin + range->size,
                          from = up(begin, align);
        if (from > end || end - from < size)
            continue;
        Range* const next = range->next;
        *link = next;
        g_free -= range->size;
        if (from > begin)
            put(begin, from - begin);
        if (end > from + size)
            put(from + size, end - from - size);
        // What is given out reads as zero.
        auto* const words = reinterpret_cast<kal_u64*>(from);
        for (kal_uintptr at = 0; at < size / sizeof(kal_u64); ++at)
            words[at] = 0;
        return words;
    }
    return nullptr;
}

void kal_free(void* at, kal_uintptr size, kal_uintptr) {
    if (at)
        put(reinterpret_cast<kal_uintptr>(at), up(size ? size : 1, kUnit));
}

int kal_memory_info(kal_memory_status* out) {
    if (!out || out->self_size < 2 * sizeof(kal_u32))
        return kal_err_invalid;
    out->present = 0;
    if (out->self_size >= 2 * sizeof(kal_u32) + sizeof(kal_u64))
        out->total_bytes = g_all, out->present |= KAL_MSTATUS_TOTAL;
    if (out->self_size >= 2 * sizeof(kal_u32) + 2 * sizeof(kal_u64))
        out->available_bytes = g_free, out->present |= KAL_MSTATUS_AVAILABLE;
    return kal_ok;
}

}  // extern "C"
