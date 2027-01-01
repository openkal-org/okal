// The beginning of a program of okal: the kernel has put its file into memory as it is, and has
// written at `okal_table' where the names of its functions are.
#include <openkal/types.h>

extern "C" {

struct okal_entry {
    const char* name;
    void* function;
};
// The kernel's, in the order of their names; an empty one is the last.
extern const okal_entry* okal_table;
// The program's own (names.S): what each of its functions goes on to.
extern okal_entry okal_gates[], okal_gates_end[];

int main(int, char**, char**);
[[gnu::weak]] int __libc_start_main(int (*)(int, char**, char**), int, char**, void (*)(),
                                    void (*)(), void (*)());
void* __dso_handle = &__dso_handle;

}  // extern "C"

namespace {

bool is_before(const char* one, const char* other) {
    while (*one && *one == *other)
        ++one, ++other;
    return static_cast<unsigned char>(*one) < static_cast<unsigned char>(*other);
}

// A function the kernel does not have: whoever calls it all the same ends there.
void lacking() {
    __builtin_trap();
}

}  // namespace

// Both tables are in the order of their names.
extern "C" kal_intptr okal_begin() {
    const okal_entry* own = okal_table;
    for (okal_entry* gate = okal_gates; gate != okal_gates_end; ++gate) {
        while (own->name && is_before(own->name, gate->name))
            ++own;
        const bool is_there = own->name && !is_before(gate->name, own->name);
        gate->function = is_there ? own->function : reinterpret_cast<void*>(lacking);
    }
    static char* nothing[] = {nullptr};
    if (__libc_start_main)
        return __libc_start_main(main, 0, nothing, nullptr, nullptr, nullptr);
    return main(0, nothing, nothing);
}
