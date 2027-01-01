// What the kernel itself says, in lines on the machine's console.
//
// Not by `std::println', whose formatting is larger than the kernel.
export module kernel.console;
import okal.library;
import openkal.stream;

export namespace kernel {

struct Hex {
    std::uint64_t value;
};

namespace detail {
inline void append(std::string& to, std::string_view text) {
    to += text;
}
inline void append(std::string& to, Hex number) {
    std::array<char, 16> digits;
    to.append("0x")
        .append(digits.data(),
                std::to_chars(digits.data(), digits.data() + digits.size(), number.value, 16).ptr);
}
inline void append(std::string& to, std::integral auto number) {
    to += std::to_string(number);
}
}  // namespace detail

/** One line: texts and numbers, one after the other. */
void say(const auto&... parts) {
    std::string line = "okal: ";
    (detail::append(line, parts), ...);
    line += '\n';
    kal_stream_write(kal_stdout(), line.data(), line.size());
}

}  // namespace kernel
