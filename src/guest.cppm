// What a program's pointers lead to, taken and given with their sizes.
//
// A pointer or a length of a program is 64 bits wide and names memory of 32: one whose upper half
// is not zero is refused where it is used (`port::read' and `port::write' look at the whole of it).
export module okal:guest;
import okal.library;
import :port;
import :types;

export namespace okal::guest {

// The bytes of a name, a message or a target; nothing where they do not lie in the program.
std::optional<std::string> text(Word address, Word length, Size limit);

template <class Kind>
std::optional<Kind> take(Word address) {
    Kind value;
    if (!address || !port::read(&value, as_size(address), sizeof value))
        return std::nullopt;
    return value;
}

template <class Kind>
bool give(Word address, const Kind& value) {
    return address && port::write(as_size(address), &value, sizeof value);
}

// What every operation that reports a length does: at most `room' bytes of the value, and the
// length it has.
Word copy(std::string_view value, Word to, Word room);

}  // namespace okal::guest
