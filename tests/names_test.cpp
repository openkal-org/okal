// openkal's functions as a program calls them, where the kernel has little memory left.
import std;
import mcpplibs.mtest;
import okal;
import okal.names;
import okal.native;

using namespace okal;
using namespace mcpplibs::mtest;

namespace {

Word call(std::string_view name, auto... given) {
    std::array<Word, 9> all{};
    std::size_t count = 0;
    const auto word = [](auto value) {
        if constexpr (std::is_pointer_v<decltype(value)>)
            return reinterpret_cast<Word>(value);
        else
            return static_cast<Word>(value);
    };
    ((all[count++] = word(given)), ...);
    const auto names = names::all();
    const auto found = std::ranges::find(names, name, [](const names::Name& one) {
        return std::string_view(one.name);
    });
    expect(fatal(found != names.end())) << name;
    return std::apply(found->function, all);
}

UTest
    shortage{"where the kernel has little memory left", [] {
                 "what would make something says that there is no memory, and makes nothing"_test =
                     [] {
                         std::array<Size, 2> handles{};
                         native::be_short(true);
                         expect(eq(call("kal_event_open", &handles[0]), Word{kNoMemory}));
                         expect(eq(call("kal_process_pipe", &handles[0], &handles[1]),
                                   Word{kNoMemory}));
                         native::be_short(false);
                         expect(eq(handles, std::array<Size, 2>{}));
                     };
                 "what gives something back does so"_test = [] {
                     constexpr Word kQueue = static_cast<Word>(Handle::event);
                     Size queue = 0;
                     expect(fatal(eq(call("kal_event_open", &queue), Word{kOk})));
                     native::be_short(true);
                     expect(eq(call("kal_event_post", queue, 1), Word{kNoMemory}));
                     call("kal_close", kQueue, queue);
                     native::be_short(false);
                     expect(eq(call("kal_event_post", queue, 1), Word{kInvalid}));
                 };
             }};

}  // namespace
