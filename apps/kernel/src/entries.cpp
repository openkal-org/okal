module kernel.entries;
import mcpplibs.openarch;
import okal.library;
import kernel.heap;
import kernel.pages;
import kernel.space;
import okal;
import okal.names;

namespace kernel::entries {

namespace {

using okal::Size;
using okal::Word;

// Behind them nothing of a program's lies.
constexpr Size kPlace = AddressSpace::kLimit - (Size{1} << 20);
constexpr Size kGate = 32;  // the longest a gate is

// At the beginning of the first page: `kReturned''s gate, and the function that leads to it.
[[gnu::section(".text.entries"), gnu::noinline, gnu::used]] void
call_and_return(Word (*function)(Word, Word), Word first, Word second) {
    reinterpret_cast<void (*)(Word)>(kPlace)(function(first, second));
}
constexpr Size kCaller = kGate, kCallerSize = 256, kTable = kCaller + kCallerSize;

std::vector<std::byte*>& pages() {
    static auto* const all = new std::vector<std::byte*>;
    return *all;
}

}  // namespace

void begin() {
    const std::span<const okal::names::Name> names = okal::names::all();
    const Size gates = kTable + (names.size() + 1) * sizeof(Entry);
    const Size texts = gates + names.size() * kGate;
    std::vector<std::byte> bytes(texts);
    arch::write_gate(bytes.data(), kReturned);
    std::memcpy(bytes.data() + kCaller, reinterpret_cast<const void*>(&call_and_return),
                kCallerSize);
    for (std::size_t index = 0; index < names.size(); ++index) {
        const std::string_view name = names[index].name;
        const Entry entry{kPlace + bytes.size(), kPlace + gates + index * kGate};
        std::memcpy(bytes.data() + kTable + index * sizeof entry, &entry, sizeof entry);
        arch::write_gate(bytes.data() + gates + index * kGate, static_cast<unsigned>(index));
        const auto* const letters = reinterpret_cast<const std::byte*>(name.data());
        bytes.insert(bytes.end(), letters, letters + name.size() + 1);
    }
    for (Size at = 0; at < bytes.size(); at += kPage) {
        std::byte* const page = Pages::take();
        if (!page)
            heap::fail();
        std::memcpy(page, bytes.data() + at, std::min<Size>(kPage, bytes.size() - at));
        pages().push_back(page);
    }
}

void show(AddressSpace& space) {
    for (std::size_t index = 0; index < pages().size(); ++index)
        space.show(kPlace + index * kPage, pages()[index]);
}

Size table() {
    return kPlace + kTable;
}
Size caller() {
    return kPlace + kCaller;
}

}  // namespace kernel::entries
