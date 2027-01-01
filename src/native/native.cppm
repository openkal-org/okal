// The kernel in a program of this system, for tests.
export module okal.native;
import okal.library;
import okal;
import okal.names;

export namespace okal::native {

// The kernel is to believe that it has little memory left, or not any more.
void be_short(bool value);

// This place is asked for much that it may fail to do: memory of a program, a task, a byte of the
// medium. So many times it was since this was called last, and the so manyth time from here on it
// fails, once; never where that is zero.
Size fail(Size when);

// What a program calls, by its name.
Word call(std::string_view name, auto... given) {
    std::array<Word, 9> all{};
    std::size_t count = 0;
    const auto word = [](auto value) {
        if constexpr (std::is_null_pointer_v<decltype(value)>)
            return Word{0};
        else if constexpr (std::is_pointer_v<decltype(value)>)
            return reinterpret_cast<Word>(value);
        else
            return static_cast<Word>(value);
    };
    ((all[count++] = word(given)), ...);
    const auto found = std::ranges::find(names::kAll, name, [](const names::Name& one) {
        return std::string_view(one.name);
    });
    if (found == names::kAll.end())
        throw std::invalid_argument(std::string(name));
    return std::apply(found->function, all);
}

}  // namespace okal::native
