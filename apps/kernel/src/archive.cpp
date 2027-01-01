module kernel.archive;
import okal.library;

namespace kernel {

namespace {

// A header is six letters and thirteen numbers of eight hexadecimal digits.
constexpr std::size_t kMagic = 6, kDigits = 8, kHeader = kMagic + 13 * kDigits;
constexpr unsigned kMode = 1, kSize = 6, kNameSize = 11;

std::optional<std::size_t> number(std::string_view header, unsigned which) {
    const std::string_view digits = header.substr(kMagic + which * kDigits, kDigits);
    std::size_t value = 0;
    const auto [end, error] =
        std::from_chars(digits.data(), digits.data() + digits.size(), value, 16);
    if (error != std::errc{} || end != digits.data() + digits.size())
        return std::nullopt;
    return value;
}

constexpr std::size_t whole(std::size_t size) {
    return (size + 3) / 4 * 4;
}

}  // namespace

bool each_member(std::span<const std::byte> archive,
                 const std::function<void(const Member&)>& with) {
    const std::string_view all(reinterpret_cast<const char*>(archive.data()), archive.size());
    for (std::size_t at = 0;;) {
        const std::string_view header = at < all.size() ? all.substr(at, kHeader) : "";
        if (header.size() != kHeader || !header.starts_with("070701"))
            return false;
        const auto mode = number(header, kMode), size = number(header, kSize),
                   name_size = number(header, kNameSize);
        if (!mode || !size || !name_size || !*name_size)
            return false;
        const std::size_t name_at = at + kHeader, from = whole(name_at + *name_size);
        if (from > all.size() || *size > all.size() - from)
            return false;
        const std::string_view name = all.substr(name_at, *name_size - 1);
        if (name == "TRAILER!!!")
            return true;
        with({name, static_cast<unsigned>(*mode), archive.subspan(from, *size)});
        at = whole(from + *size);
    }
}

}  // namespace kernel
