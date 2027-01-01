// What the loader says: the ranges of memory there are, and the command line (the boot protocol's
// "zero page").
#include <openkal/env.h>

#include "../memory.h"
#include "machine.h"

extern "C" const unsigned char __okal_end[];

namespace {

constexpr unsigned kMost = 64;
const char* g_words[kMost];
unsigned g_sizes[kMost], g_count;
base::Brought g_brought;

struct [[gnu::packed]] Memory {
    kal_u64 begin, size;
    unsigned kind;
};

kal_intptr given(const char* text, kal_uintptr size, char* to, kal_uintptr room) {
    for (kal_uintptr at = 0; at < size && at < room; ++at)
        to[at] = text[at];
    return static_cast<kal_intptr>(size);
}

}  // namespace

void machine::begin_memory(kal_uintptr parameters) {
    constexpr kal_uintptr kCount = 0x1e8, kMap = 0x2d0, kMapped = 1ull << 32;
    constexpr unsigned kUsable = 1;
    constexpr kal_uintptr kFilesAt = 0x218, kFilesSize = 0x21c, kUnit = 4096;
    const auto kernel_end = reinterpret_cast<kal_uintptr>(__okal_end);
    // What was brought lies in one of the ranges, and stays.
    const kal_uintptr files = *at<const unsigned>(parameters + kFilesAt),
                      files_end = files + *at<const unsigned>(parameters + kFilesSize);
    if (files)
        g_brought = {at(files), files_end - files};
    const auto* const map = at<const Memory>(parameters + kMap);
    for (unsigned number = 0; number < *at(parameters + kCount); ++number) {
        kal_uintptr begin = map[number].begin, end = begin + map[number].size;
        // The kernel is in the first range above a megabyte; below it lies what the loader said.
        if (map[number].kind != kUsable || end <= kernel_end)
            continue;
        if (begin < kernel_end)
            begin = kernel_end;
        if (end > kMapped)
            end = kMapped;
        if (files && files >= begin && files_end <= end) {
            base::add_memory(kDirect + begin, kDirect + (files & ~(kUnit - 1)));
            begin = files_end;
        }
        if (begin < end)
            base::add_memory(kDirect + begin, kDirect + end);
    }
}

base::Brought base::brought() {
    return g_brought;
}
unsigned char* base::at_physical(kal_u64 address) {
    return machine::at(address);
}
kal_u64 base::physical(const void* at) {
    return reinterpret_cast<kal_uintptr>(at) - machine::kDirect;
}

void machine::begin_arguments(kal_uintptr parameters) {
    constexpr kal_uintptr kLine = 0x228;
    const char* line = at<const char>(*at<const unsigned>(parameters + kLine));
    while (*line && g_count < kMost) {
        while (*line == ' ')
            ++line;
        const char* const begin = line;
        while (*line && *line != ' ')
            ++line;
        if (line != begin)
            g_words[g_count] = begin, g_sizes[g_count++] = static_cast<unsigned>(line - begin);
    }
}

extern "C" {

kal_uintptr kal_env_arg_count(void) {
    return g_count + 1;
}
kal_intptr kal_env_arg(kal_uintptr which, char* to, kal_uintptr room) {
    if (!which)
        return given("okal", 4, to, room);
    return which <= g_count ? given(g_words[which - 1], g_sizes[which - 1], to, room)
                            : -kal_err_not_found;
}
kal_uintptr kal_env_var_count(void) {
    return 0;
}
kal_intptr kal_env_var(const char*, kal_uintptr, char*, kal_uintptr) {
    return -kal_err_not_found;
}
kal_intptr kal_env_var_at(kal_uintptr, char*, kal_uintptr) {
    return -kal_err_not_found;
}
kal_intptr kal_env_image(char*, kal_uintptr) {
    return -kal_err_not_found;
}
kal_intptr kal_env_loader(char*, kal_uintptr) {
    return -kal_err_not_found;
}
kal_intptr kal_env_system(char*, kal_uintptr) {
    return -kal_err_not_found;
}
int kal_env_resources(void) {
    return KAL_RESOURCES_BALANCED;
}

}  // extern "C"
