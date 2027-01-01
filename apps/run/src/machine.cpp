// The virtual machine: an image of openkal's that its own runner starts.
module okal.run;
import std;
import mcpplibs.os.process;

namespace okal::run {

namespace {

namespace process = mcpplibs::os::process;

// For as long as the machine runs.
class Directory {
public:
    Directory() {
        std::random_device random;
        path_ = std::filesystem::temp_directory_path() /
                std::format("okal-run-{:08x}{:08x}", random(), random());
        std::filesystem::create_directory(path_);
    }
    ~Directory() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }
    Directory(const Directory&) = delete;
    Directory& operator=(const Directory&) = delete;
    std::filesystem::path operator/(std::string_view name) const {
        return path_ / name;
    }
private:
    std::filesystem::path path_;
};

// What the kernel said last: `okal: /bin/name ended with 7'. It says nothing of a zero.
int status_in(std::string_view written) {
    constexpr std::string_view kEnded = " ended with ";
    const std::size_t end = written.find_last_not_of("\r\n"),
                      from = written.substr(0, end + 1).find_last_of('\n') + 1;
    const std::string_view last = written.substr(from, end + 1 - from);
    const std::size_t at = last.rfind(kEnded);
    int status = 0;
    if (last.starts_with("okal: ") && at != last.npos)
        std::from_chars(last.data() + at + kEnded.size(), last.data() + last.size(), status);
    return status;
}

}  // namespace

Result<std::filesystem::path> installed() {
    const char* const home = std::getenv("XLINGS_HOME");
    const char* const user = std::getenv("HOME");
    const auto versions =
        (home ? std::filesystem::path(home) : std::filesystem::path(user ? user : "") / ".xlings") /
        "data/xpkgs/xim-x-luban";
    std::filesystem::path newest;
    std::vector<unsigned> highest;
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(versions, error)) {
        std::vector<unsigned> numbers;
        for (const auto part : std::views::split(entry.path().filename().string(), '.')) {
            unsigned number = 0;
            std::from_chars(part.data(), part.data() + part.size(), number);
            numbers.push_back(number);
        }
        if (numbers > highest && std::filesystem::exists(entry.path() / "bin/mvm.oke"))
            highest = numbers, newest = entry.path() / "bin";
    }
    if (newest.empty())
        return std::unexpected("there is no virtual machine: xlings install luban");
    return newest;
}

Result<End> run(const Machine& machine, std::span<const std::string> words,
                const std::function<void(std::string_view)>& heard) {
    using Clock = std::chrono::steady_clock;
    const Directory directory;
    const auto kernel = directory / "kernel", files = directory / "files";
    if (auto written = write(kernel, machine.kernel); !written)
        return std::unexpected(written.error());
    if (auto written = write(files, archive(machine.files)); !written)
        return std::unexpected(written.error());
    std::string line;
    for (const std::string& word : words)
        line += (line.empty() ? "" : " ") + word;

    process::spawn_options options;
    options.program = machine.programs / "okrun";
    options.args = {(machine.programs / "mvm.oke").string(),
                    "run",
                    "--provider",
                    (machine.programs / "openhal-cpu").string(),
                    "--kernel",
                    kernel.string(),
                    "--initrd",
                    files.string(),
                    "--memory",
                    machine.memory,
                    "--append",
                    line};
    options.in = heard ? process::stdio::inherit : process::stdio::null;
    options.err = process::stdio::output;
    options.own_unit = options.bound_lifetime = true;
    auto started = process::process::spawn(options);
    if (!started)
        return std::unexpected(started.error().message());

    End end;
    const auto begun = Clock::now();
    for (;;) {
        constexpr std::chrono::milliseconds kMoment{200};
        const auto some = started->read_output_for(kMoment);
        if (!some)
            return std::unexpected(some.error().message());
        if (*some && (*some)->empty())
            break;
        if (*some) {
            end.written += **some;
            if (heard)
                heard(**some);
        } else if (machine.most.count() && Clock::now() - begun > machine.most) {
            started->kill();
            return std::unexpected("the machine did not end; it wrote:\n" + end.written);
        }
    }
    const auto ended = started->wait();
    if (!ended)
        return std::unexpected(ended.error().message());
    if (!ended->success())
        return std::unexpected("the machine failed; it wrote:\n" + end.written);
    end.status = status_in(end.written);
    return end;
}

}  // namespace okal::run
