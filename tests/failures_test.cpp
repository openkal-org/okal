// Every single failure: a program's work is done again and again, and each time the next thing the
// kernel asks its place for is not done. Whatever fails, the call says so, what was there stays,
// nothing is left behind, and the same work is then done as if nothing had been.
import std;
import mcpplibs.mtest;
import okal;
import okal.native;

using namespace okal;
using namespace mcpplibs::mtest;
using native::call;

namespace {

// What the calls of one run answered: an error, or that it went well; and what it held is given
// back.
class Run {
public:
    Word directory = 0;

    Run() {
        call("kal_fs_preopen", 0, &directory, nullptr, 0, nullptr);
    }
    Word said(Word answer) {
        answers.push_back(answer);
        return answer;
    }
    // One that makes a handle.
    template <class... Given>
    Size made(Handle kind, std::string_view name, Given... given) {
        Size handle = 0;
        // Where the handle is put stands last, and first where it is all there is.
        said(call(name, given..., &handle));
        if (handle)
            held.emplace_back(kind, handle);
        return handle;
    }
    void hold(Handle kind, Size handle) {
        if (handle)
            held.emplace_back(kind, handle);
    }
    ~Run() {
        for (const auto& [kind, handle] : held | std::views::reverse)
            call("kal_close", std::to_underlying(kind), handle);
    }

    std::vector<Word> answers;
private:
    std::vector<std::pair<Handle, Size>> held;
};

constexpr std::string_view kKept = "kept", kMoved = "moved", kLink = "link", kInner = "inner",
                           kPlace = "place";
constexpr Word kSize = 100'000;

void files(Run& run) {
    const std::string bytes(kSize, 'x');
    std::string back(kSize, ' ');
    const auto named = [&](std::string_view name, auto... given) {
        return [&, name, given...](std::string_view what) {
            return run.said(call(what, run.directory, name.data(), name.size(), given...));
        };
    };
    named(kInner)("kal_fs_mkdir");
    const Size file = run.made(Handle::file, "kal_fs_open", run.directory, kKept.data(),
                               kKept.size(), open::read | open::write | open::create);
    run.said(call("kal_fs_write_at", file, bytes.data(), kSize, 5));
    run.said(call("kal_fs_read_at", file, back.data(), kSize, 5));
    run.said(call("kal_fs_truncate", file, 70'000));
    run.said(call("kal_fs_lock", file, 0, 10, lock::exclusive));
    named(kLink, kKept.data(), kKept.size(), 0)("kal_fs_link_create");
    std::array<char, 64> text{};
    named(kLink, text.data(), text.size())("kal_fs_link_read");
    run.said(call("kal_fs_rename", run.directory, kKept.data(), kKept.size(), run.directory,
                  kMoved.data(), kMoved.size()));
    Size listing = 0;
    run.said(call("kal_fs_list_begin", run.directory, &listing));
    for (int most = 0; most < 10; ++most) {
        Size length = 0, kind = 0;
        if (run.said(call("kal_fs_list_next", run.directory, &listing, text.data(), text.size(),
                          &length, &kind)) != kOk)
            break;
    }
    Size region = 0;
    run.said(call("kal_map_file", file, 0, 4096, 0, &region));
    if (region)
        call("kal_map_release", region, 4096);
}

void streams(Run& run) {
    Size reads = 0, writes = 0;
    run.said(call("kal_process_pipe", &reads, &writes));
    run.hold(Handle::owned_stream, reads), run.hold(Handle::owned_stream, writes);
    std::array<char, 64> text{};
    run.said(call("kal_stream_write", writes, text.data(), text.size()));
    run.said(call("kal_timeout_read", reads, text.data(), text.size(), 1));

    Size one = 0, other = 0;
    run.said(call("kal_conn_pair", shape::message, &one, &other));
    run.hold(Handle::connection, one), run.hold(Handle::connection, other);
    Carried carried{std::to_underlying(Handle::owned_stream), writes};
    Message message{sizeof message, reinterpret_cast<Size>(text.data()), 10,
                    reinterpret_cast<Size>(&carried), writes ? 1u : 0u};
    Size sent = 0;
    run.said(call("kal_conn_send", one, &message, &sent));
    const Size queue = run.made(Handle::event, "kal_event_open");
    Carried came{};
    Message room{sizeof room, reinterpret_cast<Size>(text.data()), text.size(),
                 reinterpret_cast<Size>(&came), 1};
    run.said(call("kal_event_recv", queue, other, &room, 7));
    run.said(call("kal_event_post", queue, 9));
    std::array<Completion, 4> all{};
    for (Completion& one_of_them : all)
        one_of_them.size = sizeof one_of_them;
    run.said(call("kal_event_wait", queue, all.data(), all.size(), 1));
    run.hold(static_cast<Handle>(came.kind), came.handle);

    const Place place{sizeof place, static_cast<Size>(run.directory),
                      reinterpret_cast<Size>(kPlace.data()), kPlace.size(), 0};
    const Size listener = run.made(Handle::listener, "kal_conn_listen", 0, &place);
    const Size opened = run.made(Handle::connection, "kal_conn_open", 0, &place);
    Size accepted = 0;
    run.said(call("kal_timeout_accept", listener, 1, &accepted));
    run.hold(Handle::connection, accepted);
    run.said(call("kal_stream_write", opened, text.data(), 3));
}

void memory_and_tasks(Run& run) {
    const Word range = call("kal_alloc", 1 << 20, 4096);
    run.said(range != 0);
    const Word region = call("kal_region_reserve", 1 << 20, 4096, 0);
    run.said(region != 0);
    run.said(call("kal_region_commit", region, 8192));
    run.said(call("kal_region_decommit", region, 4096));
    if (region)
        call("kal_region_release", region, 1 << 20);
    if (range)
        call("kal_free", range, 1 << 20);
    static std::atomic<int> count;
    Size task = 0;
    run.said(call(
        "kal_task_start",
        +[](Word, Word) -> Word {
            ++count;
            return 0;
        },
        nullptr, &task));
    if (task)
        call("kal_task_join", task);
    std::array<char, 64> text{};
    run.said(call("kal_env_arg", 0, text.data(), text.size()) > 0);
    run.made(Handle::job, "kal_process_job_create");
}

// What the work left in the directory, whether or not all of it was done.
void clear() {
    Word directory = 0;
    call("kal_fs_preopen", 0, &directory, nullptr, 0, nullptr);
    for (const std::string_view name : {kLink, kKept, kMoved, kInner, kPlace})
        call("kal_fs_remove", directory, name.data(), name.size());
}

// What the program holds and its memory.
std::array<Size, 2> held() {
    Guard guard;
    const Process& process = guard.process();
    return {process.handles.size(), process.space.taken()};
}

struct Done {
    std::vector<Word> answers;
    Size asked;  // how often the kernel asked its place for something
};

// The work, in which one thing is not done: the one that is asked for as the `when`th. What was
// made is given back where everything is done again.
Done done(void (*work)(Run&), Size when = 0) {
    Done result;
    {
        Run run;
        native::fail(when);
        work(run);
        result.asked = native::fail(0);
        result.answers = std::move(run.answers);
    }
    clear();
    return result;
}

void fails_everywhere(void (*work)(Run&)) {
    done(work);
    const auto before = held();
    const auto [well, asked] = done(work);
    expect(gt(asked, Size{10}));
    int told = 0;
    for (Size when = 1; when <= asked; ++when) {
        const std::vector<Word> answers = done(work, when).answers;
        // What the program gave is right, so nothing is said against it. Later calls may be given
        // what was not made.
        if (const auto [answer, usual] = std::ranges::mismatch(answers, well);
            answer != answers.end() && usual != well.end()) {
            ++told;
            expect(std::abs(*answer) != kInvalid) << "at the failure" << when;
        }
        expect(eq(held(), before)) << "after the failure" << when;
        expect(eq(done(work).answers, well)) << "after the failure" << when;
    }
    // Nearly all of them make a difference to what is answered.
    expect(ge(told, static_cast<int>(asked) / 2)) << told << "of" << asked;
    std::println("  {} failures, {} of them seen in an answer", asked, told);
}

UTest failures{"each single thing that is not done", [] {
                   "as files are made, written and listed"_test = [] { fails_everywhere(files); };
                   "as streams, connections and queues are used"_test = [] {
                       fails_everywhere(streams);
                   };
                   "as memory and tasks are taken"_test = [] {
                       fails_everywhere(memory_and_tasks);
                   };
               }};

}  // namespace
