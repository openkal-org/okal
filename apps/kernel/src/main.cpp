// okal as the kernel of a machine. What its loader brought beside it is its files; the words it was
// given are the first program and its arguments, and the machine ends with that one.
#include <okal/base.h>
#include <openkal/env.h>
import std;
import kernel.archive;
import kernel.programs;
import okal;

namespace {

using okal::control::Bytes;

Bytes bytes(std::string_view text) {
    return {text.data(), text.size()};
}

// The loader of images is the kernel's, and no file of a program's.
constexpr std::string_view kLoader = "okal/loader";
std::span<const std::byte> g_loader;

void put(const kernel::Member& member) {
    namespace control = okal::control;
    std::string_view name = member.name;
    while (name.starts_with("./") || name.starts_with('/'))
        name.remove_prefix(name.starts_with('/') ? 1 : 2);
    if (name.empty() || name == ".")
        return;
    if (name == kLoader) {
        g_loader = member.bytes;
        return;
    }
    const std::string path = "/" + std::string(name);
    int error = okal::kOk;
    if (member.is_directory()) {
        error = control::put_directory(bytes(path));
    } else if (member.is_link()) {
        error = control::put_link(bytes(path), {member.bytes.data(), member.bytes.size()});
    } else if (member.is_file()) {
        const unsigned file = control::new_file(member.is_executable());
        error = control::add_to_file(file, {member.bytes.data(), member.bytes.size()});
        if (!error)
            error = control::name_file(file, bytes(path));
        control::close_file(file);
    }
    if (error)
        std::println("okal: {} cannot be put in place: error {}", path, error);
}

std::vector<std::string> words() {
    std::vector<std::string> all;
    for (kal_uintptr which = 1; which < kal_env_arg_count(); ++which) {
        std::string word(static_cast<std::size_t>(kal_env_arg(which, nullptr, 0)), '\0');
        kal_env_arg(which, word.data(), word.size());
        all.push_back(std::move(word));
    }
    return all;
}

int run(const std::vector<std::string>& line) {
    namespace control = okal::control;
    const unsigned program = control::new_program();
    for (const std::string& word : line)
        control::argument(program, bytes(word));
    for (const auto& [name, value] : {std::pair{"PATH", "/bin"}, std::pair{"HOME", "/"}})
        control::variable(program, bytes(name), bytes(value));
    control::directory(program, bytes("/"), bytes("/"));
    for (unsigned which = 0; which < 3; ++which)
        control::stream(program, which, control::new_outlet());
    int error = control::file(program, bytes(line.front()));
    if (!error)
        error = kernel::programs::begin(program);
    if (error) {
        std::println("okal: {} cannot be started: error {}", line.front(), error);
        return 1;
    }
    if (const int status = kernel::programs::keep(program))
        std::println("okal: {} ended with {}", line.front(), status);
    return 0;
}

}  // namespace

int main() {
    const auto [at, size] = base::brought();
    if (!kernel::each_member({reinterpret_cast<const std::byte*>(at), size}, put) && size)
        std::println("okal: what was brought beside the kernel is no archive that is whole");
    const std::vector<std::string> line = words();
    if (line.empty()) {
        std::println("okal: no program is named to be started");
        return 1;
    }
    kernel::programs::prepare(g_loader);
    return run(line);
}
