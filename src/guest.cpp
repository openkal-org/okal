module okal;
import okal.library;
import :guest;
import :port;
import :types;

namespace okal {

std::optional<std::string> guest::text(Word address, Word length, Size limit) {
    if (as_size(length) > limit)
        return std::nullopt;
    std::string bytes(static_cast<std::size_t>(length), '\0');
    if (length && !port::read(bytes.data(), as_size(address), bytes.size()))
        return std::nullopt;
    return bytes;
}

Word guest::copy(std::string_view value, Word to, Word room) {
    const Size size = std::min<Size>(value.size(), as_size(room));
    if (size && !port::write(as_size(to), value.data(), size))
        return -kInvalid;
    return static_cast<Word>(value.size());
}

}  // namespace okal
