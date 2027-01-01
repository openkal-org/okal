module kernel.space;
import mcpplibs.openarch;
import okal.library;
import kernel.files;
import kernel.pages;
import okal;
import okal.base;

namespace kernel {

namespace {

using okal::Size;

constexpr unsigned kEntries = 512;
constexpr unsigned kBits = 9, kPageBits = 12;

// The kernel's own, from which every space has the addresses that are the kernel's.
std::uint64_t kernel_root() {
    static const std::uint64_t root = arch::current_space();
    return root;
}

std::uint64_t* table_at(std::uint64_t entry) {
    return reinterpret_cast<std::uint64_t*>(base::at_physical(arch::phys_of({entry})));
}
std::byte* page_at(std::uint64_t entry) {
    return reinterpret_cast<std::byte*>(base::at_physical(arch::phys_of({entry})));
}

std::uint64_t leaf(const std::byte* page, Rights rights) {
    const auto may = rights == Rights::write     ? arch::perm::read_write
                     : rights == Rights::execute ? arch::perm::read_exec
                                                 : arch::perm::read;
    return arch::make_leaf(base::physical(page), may, arch::memory_type::normal, true).bits;
}

// The processor writes into an entry as well, so only what the rights are in it is looked at.
bool is_writable(std::uint64_t entry) {
    const std::byte* const page = page_at(entry);
    const std::uint64_t writable = leaf(page, Rights::write);
    const std::uint64_t rights = writable ^ leaf(page, Rights::read);
    return (entry & rights) == (writable & rights);
}

unsigned index(Size address, int level) {
    return static_cast<unsigned>(address >> (kPageBits + kBits * static_cast<unsigned>(level))) %
           kEntries;
}

// What a page holds of a range.
Size within(Size address, Size end) {
    return std::min(end, (address / kPage + 1) * kPage) - address;
}

}  // namespace

std::unique_ptr<AddressSpace> AddressSpace::make() {
    auto* const root = reinterpret_cast<Table*>(Pages::take());
    return std::unique_ptr<AddressSpace>(root ? new AddressSpace(root) : nullptr);
}

AddressSpace::AddressSpace(Table* root) : root_(root) {
    const auto* const own = reinterpret_cast<const Table*>(base::at_physical(kernel_root()));
    std::copy_n(own, kEntries, root_);
}

AddressSpace::~AddressSpace() {
    if (is_used())
        use_none();
    each(root_, arch::space_levels() - 1, 0, [](Size, Table& entry) {
        Pages::let_go(page_at(entry));
        base::give_way();
    });
    drop(root_, arch::space_levels() - 1);
}

// The tables beneath one, and itself. What lies at the kernel's addresses is no program's.
void AddressSpace::drop(Table* table, int level) {
    const auto* const own = reinterpret_cast<const Table*>(base::at_physical(kernel_root()));
    if (level > 0)
        for (unsigned at = 0; at < kEntries; ++at)
            if (arch::is_valid({table[at]}) && (table != root_ || table[at] != own[at]))
                drop(table_at(table[at]), level - 1);
    Pages::let_go(reinterpret_cast<std::byte*>(table));
}

bool AddressSpace::is_used() const {
    return arch::current_space() == base::physical(root_);
}

void AddressSpace::use() {
    if (!is_used())
        arch::use_space(base::physical(root_));
}

void AddressSpace::use_none() {
    if (arch::current_space() != kernel_root())
        arch::use_space(kernel_root());
}

// Each page there is beneath a table.
void AddressSpace::each(Table* table, int level, Size begin,
                        const std::function<void(Size, Table&)>& with) {
    const Size size = kPage << (kBits * static_cast<unsigned>(level));
    for (unsigned at = 0; at < kEntries; ++at) {
        const Size address = begin + at * size;
        if (level == arch::space_levels() - 1 && address >= kLimit)
            return;
        if (!arch::is_valid({table[at]}))
            continue;
        if (level)
            each(table_at(table[at]), level - 1, address, with);
        else
            with(address, table[at]);
    }
}

AddressSpace::Table* AddressSpace::entry(Size address, bool makes) {
    Table* table = root_;
    for (int level = arch::space_levels() - 1; level > 0; --level) {
        Table& next = table[index(address, level)];
        if (!arch::is_valid({next})) {
            std::byte* const made = makes ? Pages::take() : nullptr;
            if (!made)
                return nullptr;
            next = arch::make_table(base::physical(made)).bits;
        }
        table = table_at(next);
    }
    return &table[index(address, 0)];
}

// An area begins here, where one lay across.
void AddressSpace::divide(Size at) {
    auto found = areas_.upper_bound(at);
    if (found == areas_.begin())
        return;
    --found;
    if (found->first == at || found->second.end <= at)
        return;
    Area after = found->second;
    after.at += at - found->first;
    found->second.end = at;
    areas_.emplace(at, after);
}

const std::pair<const Size, AddressSpace::Area>* AddressSpace::area(Size address) const {
    auto found = areas_.upper_bound(address);
    if (found == areas_.begin() || (--found)->second.end <= address)
        return nullptr;
    return &*found;
}

void AddressSpace::set(Size address, Table& entry, std::byte* page, Rights rights) {
    const bool was_there = arch::is_valid({entry});
    entry = leaf(page, rights);
    if (was_there && is_used())
        arch::forget(address);
}

void AddressSpace::provide(Size begin, Size size, Rights rights) {
    const Size end = begin + size;
    divide(begin);
    divide(end);
    for (Size at = begin; at < end;) {
        const auto after = areas_.lower_bound(at);
        if (after != areas_.end() && after->first == at) {
            at = after->second.end;
            continue;
        }
        const Size gap_ends = after == areas_.end() ? end : std::min(end, after->first);
        // One with the same rights that ends here goes on.
        const auto before = after == areas_.begin() ? areas_.end() : std::prev(after);
        if (before != areas_.end() && before->second.end == at && before->second.rights == rights &&
            !before->second.from)
            before->second.end = gap_ends;
        else
            areas_.emplace(at, Area{gap_ends, rights, {}});
        at = gap_ends;
    }
}

void AddressSpace::map(Size begin, Size size, std::shared_ptr<Paged> from, Size at) {
    withdraw(begin, size);
    areas_.emplace(begin, Area{begin + size, Rights::write, std::move(from), at});
}

void AddressSpace::withdraw(Size begin, Size size) {
    const Size end = begin + size;
    divide(begin);
    divide(end);
    for (auto at = areas_.lower_bound(begin); at != areas_.end() && at->first < end;) {
        for (Size address = at->first; address < at->second.end; address += kPage) {
            Table* const found = entry(address, false);
            if (!found) {
                // No table: nothing up to where the next one would begin.
                constexpr Size kTable = kPage * kEntries;
                address = (address / kTable + 1) * kTable - kPage;
                continue;
            }
            if (!arch::is_valid({*found}))
                continue;
            std::byte* const page = page_at(*found);
            *found = 0;
            if (is_used())
                arch::forget(address);
            Pages::let_go(page);
            base::give_way();
        }
        at = areas_.erase(at);
    }
}

bool AddressSpace::protect(Size begin, Size size, Rights rights) {
    const Size end = begin + size;
    for (Size at = begin; at < end;) {
        const auto* const found = area(at);
        if (!found)
            return false;
        at = found->second.end;
    }
    divide(begin);
    divide(end);
    for (auto at = areas_.lower_bound(begin); at != areas_.end() && at->first < end; ++at) {
        at->second.rights = rights;
        for (Size address = at->first; address < at->second.end; address += kPage)
            if (Table* const found = entry(address, false); found && arch::is_valid({*found})) {
                std::byte* const page = page_at(*found);
                const bool copies = rights == Rights::write && Pages::is_shared(page);
                set(address, *found, page, copies ? Rights::read : rights);
            }
    }
    return true;
}

void AddressSpace::show(Size address, std::byte* page) {
    areas_.emplace(address, Area{address + kPage, Rights::execute, {}});
    Pages::share(page);
    if (Table* const place = entry(address, true))
        set(address, *place, page, Rights::execute);
}

// The page of an address, as the program may use it.
AddressSpace::Reached AddressSpace::page(std::byte*& there, Size address, bool writes) {
    const auto* const found = address < kLimit ? area(address) : nullptr;
    if (!found || (writes && found->second.rights != Rights::write))
        return Reached::not_allowed;
    const Area& area = found->second;
    Table* const place = entry(address, true);
    if (!place)
        return Reached::no_memory;
    const Size begin = address / kPage * kPage;
    if (arch::is_valid({*place})) {
        there = page_at(*place);
    } else if (!area.from) {
        there = Pages::take();
        if (!there)
            return Reached::no_memory;
        set(begin, *place, there, area.rights);
        return Reached::yes;
    } else {
        there = filed(*area.from, area.at + (begin - found->first));
        if (!there)
            return Reached::no_memory;
        Pages::share(there);
        set(begin, *place, there, area.rights == Rights::write ? Rights::read : area.rights);
    }
    if (area.rights != Rights::write)
        return Reached::yes;
    // It may be somebody else's as well, until one of them writes there.
    if (!Pages::is_shared(there)) {
        set(begin, *place, there, Rights::write);
        return Reached::yes;
    }
    if (!writes)
        return Reached::yes;
    std::byte* const own = Pages::take();
    if (!own)
        return Reached::no_memory;
    std::memcpy(own, there, kPage);
    Pages::let_go(there);
    set(begin, *place, own, Rights::write);
    there = own;
    return Reached::yes;
}

AddressSpace::Reached AddressSpace::mend(Size address) {
    const auto* const found = address < kLimit ? area(address) : nullptr;
    if (!found)
        return Reached::not_allowed;
    const Rights rights = found->second.rights;
    // What is there as it is to be was used in a way that it is not for.
    const Table* const place = entry(address, false);
    if (place && arch::is_valid({*place}) && (rights != Rights::write || is_writable(*place)))
        return Reached::not_allowed;
    // One that reads a file's bytes need not have a copy of them: a write comes here again.
    const bool is_file = found->second.from && !(place && arch::is_valid({*place}));
    std::byte* there = nullptr;
    return page(there, address, rights == Rights::write && !is_file);
}

AddressSpace::Reached AddressSpace::read(void* to, Size from, Size size) {
    auto* bytes = static_cast<std::byte*>(to);
    const Size end = from + size;
    if (end < from)
        return Reached::not_allowed;
    while (from < end) {
        const Size now = within(from, end);
        std::byte* found = nullptr;
        if (const Reached how = page(found, from, false); how != Reached::yes)
            return how;
        std::memcpy(bytes, found + from % kPage, now);
        from += now, bytes += now;
        base::give_way();
    }
    return Reached::yes;
}

AddressSpace::Reached AddressSpace::write(Size to, const void* from, Size size) {
    const auto* bytes = static_cast<const std::byte*>(from);
    const Size end = to + size;
    if (end < to)
        return Reached::not_allowed;
    while (to < end) {
        const Size now = within(to, end);
        std::byte* found = nullptr;
        if (const Reached how = page(found, to, true); how != Reached::yes)
            return how;
        std::memcpy(found + to % kPage, bytes, now);
        to += now, bytes += now;
        base::give_way();
    }
    return Reached::yes;
}

AddressSpace::Reached AddressSpace::clear(Size to, Size size) {
    const Size end = to + size;
    if (end < to)
        return Reached::not_allowed;
    while (to < end) {
        const Size now = within(to, end);
        std::byte* found = nullptr;
        if (const Reached how = page(found, to, true); how != Reached::yes)
            return how;
        std::memset(found + to % kPage, 0, now);
        to += now;
        base::give_way();
    }
    return Reached::yes;
}

AddressSpace::Reached AddressSpace::word(std::uint32_t*& found, Size address, bool writes) {
    if (address % sizeof(std::uint32_t))
        return Reached::not_allowed;
    std::byte* there = nullptr;
    const Reached how = page(there, address, writes);
    if (how == Reached::yes)
        found = reinterpret_cast<std::uint32_t*>(there + address % kPage);
    return how;
}

bool AddressSpace::copy(AddressSpace& other) {
    bool is_done = true;
    areas_ = other.areas_;
    other.each(other.root_, arch::space_levels() - 1, 0, [&](Size address, Table& theirs) {
        Table* const own = is_done ? entry(address, true) : nullptr;
        if (!own) {
            is_done = false;
            return;
        }
        std::byte* const page = page_at(theirs);
        if (arch::is_valid({*own}))
            return;  // what every program has
        Pages::share(page);
        const auto* const found = area(address);
        const Rights rights =
            found && found->second.rights == Rights::execute ? Rights::execute : Rights::read;
        *own = leaf(page, rights);
        other.set(address, theirs, page, rights);
        base::give_way();
    });
    return is_done;
}

}  // namespace kernel
