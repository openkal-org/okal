// A program that harms itself: it takes of each thing until it is refused. It is told so by the
// reason, has as much again once it gave back what it had, and other programs start meanwhile. A
// kernel that runs out of memory itself ends the machine, which ends these cases.
import std;
import mcpplibs.mtest;
import openkal.env;
import openkal.event;
import openkal.fs;
import openkal.memory;
import openkal.process;
import openkal.region;
import openkal.stream;
import openkal.task;
import openkal.time;
import openkal.types;

using namespace mcpplibs::mtest;

namespace {

void close(kal_uintptr kind, kal_uintptr handle) {
    kal_close({kind, handle});
}
kal_dir here() {
    kal_dir directory{};
    kal_fs_preopen(0, &directory, nullptr, 0, nullptr);
    return directory;
}

// --- programs: this one once more, as one of its children

int start(std::string_view child, std::initializer_list<std::string> given, kal_stream out,
          kal_process& program) {
    const std::vector<std::string> all = child_command(child, std::vector<std::string>(given));
    std::vector<const char*> words;
    std::vector<kal_uintptr> sizes;
    for (const std::string& word : all)
        words.push_back(word.data()), sizes.push_back(word.size());
    const kal_spawn how{.base = here(), .work = here()};
    // What is said as one is ended goes where nobody reads.
    const kal_spawn_streams streams{kal_stdin(), out, out};
    // Names begin at the directory and not with a `/'.
    return kal_process_spawn(&how, words[0] + 1, sizes[0] - 1, words.data(), sizes.data(),
                             words.size(), nullptr, nullptr, 0, &streams, &program);
}

struct End {
    int error = 0;
    int status = 0;
    int terminated = 0;
};
End ended(kal_process program) {
    End end;
    end.error = kal_process_wait(program, &end.status, &end.terminated);
    close(kal::kind::process, program.h);
    return end;
}
End run(std::string_view child, std::initializer_list<std::string> given = {}) {
    kal_process program{};
    if (const int error = start(child, given, kal_stdout(), program))
        return {.error = error};
    return ended(program);
}

const child ends{"ends", [](std::vector<std::string>) { return 7; }};
const child waits{"waits", [](std::vector<std::string>) {
                      kal_stream_write(kal_stdout(), "r", 1);
                      kal_time_sleep(~kal_u64{0} >> 1);
                      return 0;
                  }};

// --- taking of a thing

struct Taken {
    std::size_t count = 0;
    long long error = 0;
};

// Many of a thing, each made by `make' and given back by `end'. The list of them is there before
// the first, for later there may be no memory for it.
template <class Thing>
Taken many(const std::function<long long(Thing&)>& make, const std::function<void(Thing&)>& end) {
    Taken taken;
    static std::array<Thing, 262144> things;
    while (taken.count < things.size() && !(taken.error = make(things[taken.count])))
        ++taken.count;
    for (std::size_t at = 0; at < taken.count; ++at)
        end(things[at]);
    return taken;
}

template <kal_uintptr kSize>
Taken ranges() {
    return many<void*>(
        [](void*& range) -> long long {
            range = kal_alloc(kSize, 4096);
            if (!range)
                return kal_err_no_memory;
            std::memset(range, 1, kSize);
            return 0;
        },
        [](void*& range) { kal_free(range, kSize, 4096); });
}

Taken pipes() {
    struct Pipe {
        kal_stream reading, writing;
    };
    return many<Pipe>(
        [](Pipe& pipe) -> long long {
            if (const int error = kal_process_pipe(&pipe.reading, &pipe.writing))
                return error;
            std::array<char, 4096> some{};
            kal_stream_write(pipe.writing, some.data(), some.size());
            return 0;
        },
        [](Pipe& pipe) {
            close(kal::kind::stream_owned, pipe.reading.h);
            close(kal::kind::stream_owned, pipe.writing.h);
        });
}

Taken queues() {
    return many<kal_event>([](kal_event& queue) -> long long { return kal_event_open(&queue); },
                           [](kal_event& queue) { close(kal::kind::event, queue.h); });
}

constexpr auto kWritten = (kal::fs::open::create | kal::fs::open::write).bits;

Taken files() {
    const kal_dir directory = here();
    // Without memory of its own: there may be none.
    static std::array<char, 32> text;
    const auto name = [](std::size_t which) -> std::string_view {
        return {text.data(), std::format_to_n(text.data(), text.size(), "exhausts-{}", which).out};
    };
    Taken taken;
    for (;;) {
        const std::string_view called = name(taken.count);
        kal_file file{};
        taken.error = kal_fs_open(directory, called.data(), called.size(), kWritten, &file);
        if (taken.error)
            break;
        const kal_intptr wrote = kal_stream_write(kal_stream_of({kal::kind::file, file.h}),
                                                  called.data(), called.size());
        close(kal::kind::file, file.h);
        ++taken.count;
        if (wrote < 0) {
            taken.error = -wrote;
            break;
        }
    }
    for (std::size_t which = 0; which < taken.count; ++which) {
        const std::string_view called = name(which);
        kal_fs_remove(directory, called.data(), called.size());
    }
    return taken;
}

Taken one_file() {
    const kal_dir directory = here();
    constexpr std::string_view kName = "exhausts-large";
    kal_file file{};
    Taken taken;
    taken.error = kal_fs_open(directory, kName.data(), kName.size(), kWritten, &file);
    static std::array<char, 1 << 20> some;
    some.fill('x');
    while (!taken.error) {
        const kal_intptr wrote =
            kal_stream_write(kal_stream_of({kal::kind::file, file.h}), some.data(), some.size());
        if (wrote < 0)
            taken.error = -wrote;
        else
            ++taken.count;
    }
    close(kal::kind::file, file.h);
    kal_fs_remove(directory, kName.data(), kName.size());
    return taken;
}

Taken tasks() {
    static std::atomic<std::uint32_t> over;
    static const auto* const word = reinterpret_cast<const kal_u32*>(&over);
    over = 0;
    return many<kal_task>(
        [](kal_task& task) -> long long {
            return kal_task_start(
                [](void*) {
                    while (!over)
                        kal_task_wait(word, 0, 0);
                },
                nullptr, &task);
        },
        [](kal_task& task) {
            if (!over.exchange(1))
                kal_task_wake(word, ~kal_uintptr{0}, nullptr);
            kal_task_join(task);
        });
}

// Each has to say that it runs: one may be begun and find no memory for its first pages.
Taken programs() {
    return many<kal_process>(
        [](kal_process& program) -> long long {
            kal_stream reading{}, writing{};
            if (const int error = kal_process_pipe(&reading, &writing))
                return error;
            const int error = start("waits", {}, writing, program);
            close(kal::kind::stream_owned, writing.h);
            char said = 0;
            const bool runs = !error && kal_stream_read(reading, &said, 1) == 1;
            close(kal::kind::stream_owned, reading.h);
            if (!error && !runs)
                ended(program);
            return runs ? 0 : error ? error : kal_err_no_memory;
        },
        [](kal_process& program) {
            kal_process_terminate(program);
            ended(program);
        });
}

// How much of the machine's memory is free, in KiB.
std::size_t left() {
    // What a program that just ended had is the kernel's to take back.
    kal_time_sleep(20'000'000);
    kal_memory_status now{};
    now.self_size = sizeof now;
    return kal_memory_info(&now) == kal_ok ? now.available_bytes >> 10 : 0;
}

// `takes' is what one of them takes at most, in KiB: where much is free, there are as many.
void exhaust(Taken (*take)(), std::size_t takes) {
    const auto is_told = [](long long error) {
        return error == kal_err_no_memory || error == kal_err_no_space;
    };
    const Taken first = take();
    const std::size_t before = left();
    const Taken again = take();
    const std::size_t after = left();
    std::println("{}, then {}; {} KiB are left, then {}", first.count, again.count, before, after);
    expect(is_told(first.error)) << first.error;
    expect(is_told(again.error)) << again.error;
    expect(ge(again.count * takes, before / 10 * 9));
    expect(ge(after, before / 10 * 9));
    const End end = run("ends");
    expect(eq(end.error, 0));
    expect(eq(end.status, 7));
}

// --- calls within calls

// The kernel's functions, which lie at one place in every program, in the order of their names.
struct Function {
    const char* name;
    void* address;
};
const Function* const kFunctions = reinterpret_cast<const Function*>(0x7ffffff00000 + 32 + 256);

// A call in which the kernel calls the program, which makes the same call, and so on; the last of
// them writes a file, which takes more of the kernel's stack than other calls do.
using Each = int (*)(int (*)(const void*, void*), void*);
Each each() {
    for (const Function* at = kFunctions; at->name; ++at)
        if (std::string_view(at->name) == "oki_each")
            return reinterpret_cast<Each>(at->address);
    return nullptr;
}
int within(const void*, void* left) {
    if (--*static_cast<int*>(left))
        return each()(within, left);
    const kal_dir directory = here();
    constexpr std::string_view kName = "exhausts-within";
    kal_file file{};
    if (kal_fs_open(directory, kName.data(), kName.size(), kWritten, &file))
        return 1;
    static std::array<char, 65536> some;
    const kal_intptr wrote =
        kal_stream_write(kal_stream_of({kal::kind::file, file.h}), some.data(), some.size());
    close(kal::kind::file, file.h);
    kal_fs_remove(directory, kName.data(), kName.size());
    return wrote == static_cast<kal_intptr>(some.size()) ? 7 : 1;
}
const child calls{"calls", [](std::vector<std::string> given) {
                      int levels = std::stoi(given.at(0));
                      return each()(within, &levels);
                  }};

UTest exhausts{"a program takes all there is", [] {
                   "of memory in large ranges"_test = [] { exhaust(ranges<1 << 20>, 1100); };
                   "of memory in pages"_test = [] { exhaust(ranges<4096>, 5); };
                   "of pipes that hold something"_test = [] { exhaust(pipes, 6); };
                   "of queues"_test = [] { exhaust(queues, 1); };
                   "of files"_test = [] { exhaust(files, 2); };
                   "of one file"_test = [] { exhaust(one_file, 1100); };
                   "of tasks"_test = [] { exhaust(tasks, 50); };
                   "of programs"_test = [] { exhaust(programs, 4000); };
                   "of calls within calls"_test = [] {
                       const End few = run("calls", {"15"}), many = run("calls", {"1000"});
                       expect(eq(few.terminated, 0));
                       expect(eq(few.status, 7));
                       expect(eq(many.terminated, 1));
                       expect(eq(run("ends").status, 7));
                   };
               }};

}  // namespace
