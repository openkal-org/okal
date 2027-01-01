// openkal's functions as a program calls them: which there are, and what they say where the kernel
// has little memory left.
import std;
import mcpplibs.mtest;
import okal;
import okal.names;
import okal.native;

using namespace okal;
using namespace mcpplibs::mtest;

namespace {

constexpr auto kName = [](const names::Name& one) { return std::string_view(one.name); };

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
    const auto found = std::ranges::find(names::kAll, name, kName);
    expect(fatal(found != names::kAll.end())) << name;
    return std::apply(found->function, all);
}

// What a program that writes a line and ends calls.
constexpr bool is_of_hello(std::string_view name) {
    return name == "kal_stdout" || name == "kal_stream_write" || name == "kal_exit";
}

UTest choice{"which of them a place shows", [] {
                 "all of them, each once"_test = [] {
                     std::set<std::string_view> names;
                     for (const names::Name& one : names::kAll)
                         expect(names.insert(one.name).second) << one.name;
                     expect(ge(names.size(), 203U));
                     constexpr Size kDebug = at(18), kSchedule = at(20);
                     expect(eq(static_cast<Size>(call("kal_interfaces")) | interface::executable,
                               (at(22) - 1) & ~(kDebug | kSchedule)));
                 };
                 "those that are chosen, and the others refused as openkal says it"_test = [] {
                     constexpr auto& kChosen = names::kChosen<is_of_hello>;
                     const auto answer = [&](std::string_view name) {
                         const auto found = std::ranges::find(kChosen, name, kName);
                         expect(fatal(found != kChosen.end())) << name;
                         return found->function(0, 0, 0, 0, 0, 0, 0, 0, 0);
                     };
                     expect(eq(static_cast<Size>(answer("kal_interfaces")),
                               interface::abort | interface::stream));
                     expect(eq(answer("kal_fs_open"), Word{kNotSupported}));
                     expect(eq(answer("kal_fs_read_at"), Word{-kNotSupported}));
                     expect(eq(answer("kal_alloc"), Word{0}));
                 };
             }};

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
