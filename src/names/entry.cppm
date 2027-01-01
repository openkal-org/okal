// How a call of a program comes to a function of the kernel.
export module okal.names:entry;
import okal.library;
import okal;

export namespace okal::names {

// What each of openkal's functions is called as: its first eight arguments, a pointer or a number
// in each, and where the others lie. It is one type, for a module of okbc imports all of them by it
// and a trap has no other. An argument that a call does not have holds anything.
using Function = Word (*)(Word, Word, Word, Word, Word, Word, Word, Word, Word);

struct Name {
    const char* name;
    Function function;
};

// What a call answers that failed: an error, a negated one where it counts otherwise, or nothing.
enum class Answer { error, negated, zero };

// A name with what is called in its place where the kernel has nothing of it.
struct Offer : Name {
    Function without;
};

// Where the caller's further arguments lie.
struct Stack {
    Size at;
};

}  // namespace okal::names

namespace okal::names {

// How many of a call's words a parameter of the kernel's function takes.
template <class Kind>
constexpr std::size_t kWords = std::is_class_v<Kind> ? sizeof(Kind) / sizeof(Word) : 1;
template <>
constexpr std::size_t kWords<Guard> = 0;
template <>
constexpr std::size_t kWords<Stack> = 0;
template <>
constexpr std::size_t kWords<connections::At> = 1;

template <class Kind>
Kind taken(const Word* words) {
    if constexpr (std::is_same_v<Kind, connections::At>) {
        return connections::place_of(*words);
    } else if constexpr (std::is_same_v<Kind, bool>) {
        return static_cast<std::int32_t>(*words) != 0;
    } else if constexpr (std::is_class_v<Kind>) {
        Kind all;
        std::memcpy(&all, words, sizeof all);
        return all;
    } else {
        return static_cast<Kind>(*words);
    }
}

template <Answer kAnswer, Word kError>
constexpr Word kFailed = kAnswer == Answer::error     ? kError
                         : kAnswer == Answer::negated ? -kError
                                                      : 0;

template <Answer kAnswer>
Word without(Word, Word, Word, Word, Word, Word, Word, Word, Word) {
    return kFailed<kAnswer, kNotSupported>;
}

template <class>
struct Entry;
template <class Result, class... Parameters>
struct Entry<Result (*)(Parameters...)> {
    static constexpr Answer kUsual = std::is_same_v<Result, int>    ? Answer::error
                                     : std::is_same_v<Result, Word> ? Answer::negated
                                                                    : Answer::zero;
    // The kernel's lock, where the function asks for it.
    static constexpr bool kLocks = (std::is_same_v<Parameters, Guard&> || ...);
    static constexpr std::size_t kCount = (kWords<std::remove_cvref_t<Parameters>> + ... + 0);

    template <auto kFunction, bool kMakes, Answer kAnswer>
    static Word call(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word stack) {
        if constexpr (kMakes)
            if (port::is_short())
                return kFailed<kAnswer, kNoMemory>;
        std::array<Word, std::max<std::size_t>(kCount, 8)> words{a, b, c, d, e, f, g, h};
        if constexpr (kCount > 8)
            if (!port::read(&words[8], as_size(stack), (kCount - 8) * sizeof(Word)))
                return kFailed<kAnswer, kInvalid>;
        std::conditional_t<kLocks, Guard, Stack> held;
        if constexpr (std::is_same_v<decltype(held), Stack>)
            held.at = as_size(stack);
        const Word answer =
            run<kFunction>(held, words.data(), std::index_sequence_for<Parameters...>{});
        // What the program gave is not invalid where it was there to be used, and no memory was.
        return port::has_lacked() && answer == kFailed<kAnswer, kInvalid>
                   ? kFailed<kAnswer, kNoMemory>
                   : answer;
    }
private:
    template <auto kFunction, std::size_t... kAt>
    static Word run(auto& held, const Word* words, std::index_sequence<kAt...>) {
        if constexpr (std::is_void_v<Result>)
            return kFunction(given<kAt, std::remove_cvref_t<Parameters>>(held, words)...), 0;
        else
            return static_cast<Word>(
                kFunction(given<kAt, std::remove_cvref_t<Parameters>>(held, words)...));
    }
    // The parameter that is the so manyth, behind those before it.
    template <std::size_t kAt, class Kind>
    static decltype(auto) given(auto& held, const Word* words) {
        constexpr std::size_t kSizes[] = {kWords<std::remove_cvref_t<Parameters>>...};
        constexpr std::size_t kPlace = std::accumulate(kSizes, kSizes + kAt, std::size_t{0});
        if constexpr (std::is_same_v<Kind, std::remove_cvref_t<decltype(held)>>)
            return (held);
        else
            return taken<Kind>(words + kPlace);
    }
};

}  // namespace okal::names

export namespace okal::names {

// The name of a function of the kernel, which takes what the call has as its own parameters.
template <auto kFunction, Answer kAnswer = Entry<decltype(kFunction)>::kUsual>
consteval Offer does(const char* name) {
    return {{name, &Entry<decltype(kFunction)>::template call<kFunction, false, kAnswer>},
            &without<kAnswer>};
}
// The same for one that would make something. It is refused while the kernel has little memory
// left.
template <auto kFunction, Answer kAnswer = Entry<decltype(kFunction)>::kUsual>
consteval Offer makes(const char* name) {
    return {{name, &Entry<decltype(kFunction)>::template call<kFunction, true, kAnswer>},
            &without<kAnswer>};
}

}  // namespace okal::names
