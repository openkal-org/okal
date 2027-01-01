// okal-run [OPTIONS] PROGRAM [WORDS...]: a program on okal, in a virtual machine of its own.
import std;
import okal.run;

namespace {

namespace run = okal::run;

constexpr std::string_view kUsage =
    "okal-run [OPTIONS] PROGRAM [WORDS...]\n"
    "okal-run --needs IMAGE...: the features of the kernel they cannot do without\n"
    "  --kernel FILE     okal's kernel; otherwise what OKAL_KERNEL names\n"
    "  --loader FILE     what starts images of openkal; otherwise what OKAL_LOADER names\n"
    "  --machine DIR     the virtual machine's programs; otherwise xlings' package `luban'\n"
    "  --memory SIZE     the machine's memory, as 64M\n"
    "  --file PATH=FILE  a further file the program finds\n"
    "  --alone           PROGRAM is its own kernel (x86_64-okal-musl)\n"
    "PROGRAM may be a program linked for okal, or an image of openkal (.oke).\n";

[[noreturn]] void fail(std::string_view why) {
    std::println(std::cerr, "okal-run: {}", why);
    std::exit(125);
}
std::string bytes_of(const std::filesystem::path& file) {
    auto bytes = run::read(file);
    if (bytes && run::is_linked(*bytes))
        bytes = run::as_it_lies(*bytes);
    if (!bytes)
        fail(std::format("{}: {}", file.string(), bytes.error()));
    return *std::move(bytes);
}
// As `mcpp build --features' takes them.
int tell_needs(std::span<char* const> images) {
    std::set<std::string_view> all;
    for (const char* const image : images) {
        const auto bytes = run::read(image);
        const auto names = bytes ? run::needs(*bytes) : std::unexpected(bytes.error());
        if (!names)
            fail(std::format("{}: {}", image, names.error()));
        all.insert(names->begin(), names->end());
    }
    std::string words;
    for (const std::string_view name : all)
        words += std::format("{}{}", words.empty() ? "" : ",", name);
    std::println("{}", words);
    return 0;
}
std::string named(const char* name) {
    const char* const value = std::getenv(name);
    return value ? value : "";
}

}  // namespace

int main(int count, char** given) {
    if (count > 1 && std::string_view(given[1]) == "--needs")
        return tell_needs(std::span(given + 2, given + count));
    std::string kernel = named("OKAL_KERNEL"), loader = named("OKAL_LOADER");
    run::Machine machine;
    bool is_alone = false;
    int at = 1;
    for (; at < count && std::string_view(given[at]).starts_with("--"); at += 2) {
        const std::string_view option = given[at];
        if (option == "--alone") {
            is_alone = true;
            --at;
            continue;
        }
        if (at + 1 == count) {
            std::print("{}", kUsage);
            return option == "--help" ? 0 : 125;
        }
        const std::string value = given[at + 1];
        if (option == "--kernel")
            kernel = value;
        else if (option == "--loader")
            loader = value;
        else if (option == "--machine")
            machine.programs = value;
        else if (option == "--memory")
            machine.memory = value;
        else if (const auto is = value.find('='); option == "--file" && is != value.npos)
            machine.files.push_back({value.substr(0, is), bytes_of(value.substr(is + 1))});
        else
            fail(std::format("`{} {}' is not known", option, value));
    }
    if (at == count) {
        std::print("{}", kUsage);
        return 125;
    }
    const std::filesystem::path program = given[at];
    const std::string place = "bin/" + program.filename().string();
    if (is_alone)
        kernel = program.string();
    else
        machine.files.push_back({place, bytes_of(program)});
    if (kernel.empty())
        fail("no kernel is named: --kernel, or OKAL_KERNEL");
    machine.kernel = bytes_of(kernel);
    if (machine.programs.empty()) {
        const auto found = run::installed();
        if (!found)
            fail(found.error());
        machine.programs = *found;
    }
    if (!loader.empty() && !is_alone)
        machine.files.push_back({"okal/loader", bytes_of(loader)});
    std::vector<std::string> words;
    if (!is_alone)
        words.push_back("/" + place);
    words.insert(words.end(), given + at + 1, given + count);
    const auto end =
        run::run(machine, words, [](std::string_view some) { std::cout << some << std::flush; });
    if (!end)
        fail(end.error());
    return end->status;
}
