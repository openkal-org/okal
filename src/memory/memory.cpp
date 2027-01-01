module okal;
import okal.library;
import :guest;
import :port;
import :memory;
import :process;
import :types;

namespace okal::memory {

namespace {

// Whether the unit may have so much more; its programs end together where not, this one with them.
bool is_allowed(const Process& process, Size more) {
    if (!process.unit || !process.unit->memory_limit ||
        memory_of(*process.unit) + more <= process.unit->memory_limit)
        return true;
    const Ref<Unit> unit = process.unit;
    end_unit(*unit, cause::ended, kByLimit);
    return false;
}

// What is not used any more of a range reads as zero from here on.
bool clear_left(Process& process, Size address, Size size) {
    Backing& backing = process.backing;
    while (const Range part = backing.left(address, address + size)) {
        if (!port::clear(part.begin, part.size))
            return false;
        backing.cleared(part.begin, part.size);
    }
    return true;
}

}  // namespace

Size take(Process& process, Size size, Size alignment, bool zeroed, Size at) {
    if (!is_allowed(process, size))
        return 0;
    const Size address = !at                               ? process.space.take(size, alignment)
                         : process.space.take_at(at, size) ? at
                                                           : 0;
    if (!address)
        return 0;
    if (!port::provide(process.number, address, size) ||
        (zeroed && !clear_left(process, address, size))) {
        process.space.give_back(address, size);
        return 0;
    }
    process.backing.add(address, size);
    return address;
}

namespace {

// What is not used any more; whether nothing of it is left.
bool withdraw(Process& process, Size address, Size size) {
    process.backing.remove(address, size);
    if (!port::withdraw(process.number, address, size))
        return false;
    process.backing.cleared(address, size);
    return true;
}

}  // namespace

void give_back(Process& process, Size address, Size size) {
    withdraw(process, address, size);
    process.space.give_back(address, size);
}

Word allocate(Guard& guard, Word size, Word alignment) {
    if (!std::has_single_bit(as_size(alignment)))
        return 0;
    return static_cast<Word>(
        take(guard.process(), std::max<Size>(as_size(size), 1), as_size(alignment), false));
}

void release(Guard& guard, Word address, Word size) {
    constexpr Size kPiece = Size{1} << 20;
    Process& process = guard.process();
    Size begin = as_size(address), left = std::max<Size>(as_size(size), 1);
    if (!address)
        return;
    // A range is nobody else's until all of it is back. Of one that was never given out there is
    // nothing to go through.
    for (; left > kPiece && left <= process.space.taken(); begin += kPiece, left -= kPiece) {
        withdraw(process, begin, kPiece);
        guard.share();
    }
    withdraw(process, begin, left);
    process.space.give_back(as_size(address), std::max<Size>(as_size(size), 1));
}

int info(Guard& guard, Word out) {
    constexpr std::uint32_t kLeast = 8;
    constexpr std::uint32_t kTotal = 1;
    constexpr std::uint32_t kAvailable = 2;
    std::uint32_t size = 0;
    if (!out || !port::read(&size, as_size(out), sizeof size) || size < kLeast)
        return kInvalid;
    MemoryStatus status{.self_size = size, .present = 0, .total = 0, .available = 0};
    if (!port::memory(status.total, status.available)) {
        const Space& space = guard.process().space;
        status.total = space.limit();
        status.available = space.limit() - std::min(space.limit(), space.taken());
    }
    if (size >= 16)
        status.present |= kTotal;
    if (size >= 24)
        status.present |= kAvailable;
    return port::write(as_size(out), &status, std::min<Size>(size, sizeof status)) ? kOk : kInvalid;
}

namespace {

bool whole(Word address, Word size) {
    return as_size(address) % kGranularity == 0 && as_size(size) % kGranularity == 0;
}

}  // namespace

// Addresses that are only reserved have no memory yet: there is some once a part is committed.
Word reserve(Guard& guard, Word size, Word alignment, Size flags) {
    if (flags & ~kRegionCommit)
        return 0;
    if (!size || !whole(size, 0) || !std::has_single_bit(as_size(alignment)) ||
        as_size(alignment) < kGranularity)
        return 0;
    if (flags & kRegionCommit)
        return static_cast<Word>(take(guard.process(), as_size(size), as_size(alignment), true));
    return static_cast<Word>(guard.process().space.take(as_size(size), as_size(alignment)));
}

int commit(Guard& guard, Word address, Word size) {
    if (!address || !whole(address, size))
        return kInvalid;
    Process& process = guard.process();
    const Size begin = as_size(address);
    const Size end = begin + as_size(size);
    if (end > process.space.limit() || end < begin)
        return kInvalid;
    if (!is_allowed(process, as_size(size)) ||
        !port::provide(process.number, begin, as_size(size)) ||
        !clear_left(process, begin, as_size(size)))
        return kNoMemory;
    process.backing.add(begin, as_size(size));
    return kOk;
}

// Where the memory cannot be given back, what is left is that it reads as zero.
int decommit(Guard& guard, Word address, Word size) {
    if (!address || !whole(address, size))
        return kInvalid;
    Process& process = guard.process();
    const Size begin = as_size(address);
    const Size end = begin + as_size(size);
    if (end > process.space.limit() || end < begin)
        return kInvalid;
    return withdraw(process, begin, as_size(size)) || clear_left(process, begin, as_size(size))
               ? kOk
               : kNoMemory;
}

int discard(Word address, Word size) {
    return address && whole(address, size) ? kOk : kInvalid;
}

}  // namespace okal::memory
