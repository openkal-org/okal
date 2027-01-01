module okal;
import okal.library;
import :exec;
import :files;
import :memory;
import :port;
import :process;
import :types;
import :volume;

namespace okal::exec {

namespace {

// A part of a region that was given one use, which is the only one it has.
constexpr Size whole(Size size) {
    return (size + kGranularity - 1) / kGranularity * kGranularity;
}
bool is_whole(Size value) {
    return value % kGranularity == 0;
}

Executable* region_at(Process& process, Word address) {
    const auto found = process.executables.find(as_size(address));
    return found == process.executables.end() ? nullptr : &found->second;
}

// The region, where the part lies in it and is as it was when it was given; or why not.
int writable_part(Process& process, Word address, Size offset, Size size, Executable*& region) {
    region = region_at(process, address);
    if (!region || !size || !is_whole(offset) || !is_whole(size) || offset > region->size ||
        size > region->size - offset)
        return kInvalid;
    if (region->kept.part(offset, offset + size))
        return kPermission;
    return region->used.part(offset, offset + size) ? kInvalid : kOk;
}

}  // namespace

Size properties() {
    static const bool is_there = port::protect(0, 0, 0, port::Rights::execute);
    return is_there ? exec::available | exec::file | exec::place | exec::seal_forever : 0;
}

Word allocate(Guard& guard, Word at, Word size) {
    if (!properties() || !size || !is_whole(as_size(at)))
        return 0;
    Process& process = guard.process();
    const Size length = whole(as_size(size));
    if (length < as_size(size))
        return 0;
    const Size address = memory::take(process, length, kGranularity, true, as_size(at));
    if (address)
        process.executables.emplace(address, Executable{.size = length});
    return static_cast<Word>(address);
}

int publish(Guard& guard, Word address, Size offset, Size size) {
    Executable* region = nullptr;
    if (const int error = writable_part(guard.process(), address, offset, size, region))
        return error;
    region->used.add(offset, size);
    return port::protect(guard.process().number, as_size(address) + offset, size,
                         port::Rights::execute)
               ? kOk
               : kInvalid;
}

int seal(Guard& guard, Word address, Size offset, Size size, Size flags) {
    Process& process = guard.process();
    Executable* const region = region_at(process, address);
    if (!region || (flags & ~exec::forever) || !size || !is_whole(offset) || !is_whole(size) ||
        offset > region->size || size > region->size - offset)
        return kInvalid;
    if (region->kept.part(offset, offset + size))
        return kPermission;
    // What runs, or is a file's to read, can be written by nobody, and stays as it is.
    Ranges rest;
    rest.add(offset, size);
    rest.remove(region->used);
    rest.each([&](Range part) {
        port::protect(process.number, as_size(address) + part.begin, part.size, port::Rights::read);
    });
    region->used.add(offset, size);
    if (flags & exec::forever)
        region->kept.add(offset, size);
    return kOk;
}

int map(Guard& guard, Word address, Size offset, Size size, Word file, Size at, Size how) {
    Process& process = guard.process();
    Executable* region = nullptr;
    if (how & ~(exec::executes | exec::early | exec::marked | exec::written) ||
        ((how & exec::written) && (how & exec::executes)) || at % map::alignment)
        return kInvalid;
    if (const int error = writable_part(process, address, offset, size, region))
        return error;
    const int error = files::map_at(guard, file, at, size, as_size(address) + offset);
    if (error)
        return error;
    // A part that is written is the program's own, and may be sealed after.
    if (how & exec::written)
        return kOk;
    region->used.add(offset, size);
    port::protect(process.number, as_size(address) + offset, size,
                  how & exec::executes ? port::Rights::execute : port::Rights::read);
    return kOk;
}

void release(Guard& guard, Word address, Size size) {
    Process& process = guard.process();
    Executable* const region = region_at(process, address);
    // One with a part that was sealed for as long as the program lives stays that long.
    if (!region || region->size != whole(size) || region->kept.size())
        return;
    memory::give_back(process, as_size(address), region->size);
    process.executables.erase(as_size(address));
}

}  // namespace okal::exec
