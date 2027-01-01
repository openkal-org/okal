// The volume that is kept: whatever moment the writing is cut off at, what is read again is the
// volume as it was at one moment, the last that was finished or the one that was being written.
import std;
import mcpplibs.mtest;
import okal;

using namespace okal;
using mcpplibs::mtest::UTest;

namespace {

using Bytes = std::vector<std::byte>;

// A medium in memory that remembers all that was done to it, in order.
class Recorded final : public port::Medium {
public:
    enum class Kind { resize, write, flush };
    struct Done {
        Kind kind;
        Size at = 0;
        Bytes bytes;
    };
    explicit Recorded(Bytes begin = {}) : now(std::move(begin)) {}

    Size size() override {
        return now.size();
    }
    bool resize(Size size) override {
        if (size > room)
            return false;
        now.resize(size);
        done.push_back({Kind::resize, size, {}});
        return true;
    }
    bool read(Size at, std::span<std::byte> to) override {
        if (at + to.size() > now.size())
            return false;
        std::copy_n(now.data() + at, to.size(), to.data());
        ++reads;
        return true;
    }
    bool write(Size at, std::span<const std::byte> from) override {
        if (at + from.size() > now.size())
            return false;
        std::ranges::copy(from, now.begin() + static_cast<std::ptrdiff_t>(at));
        done.push_back({Kind::write, at, Bytes(from.begin(), from.end())});
        return true;
    }
    bool flush() override {
        done.push_back({Kind::flush, 0, {}});
        return !fails;
    }

    Bytes now;
    std::vector<Done> done;
    Size room = Size{1} << 40;
    Size reads = 0;
    bool fails = false;
};

void reopen(port::Medium& medium, int expected = kOk, std::string_view from = {}) {
    store().close();
    volume().clear();
    const int error = store().open(medium, Size{1} << 30, false, from);
    mcpplibs::mtest::expect(error == expected) << "error" << error;
}

// A file as the keeper puts it there, and as it reads it.
int put(std::string_view path, std::string_view bytes, bool executable = false) {
    const unsigned file = control::new_file(executable);
    int error = control::add_to_file(file, {bytes.data(), bytes.size()});
    if (!error)
        error = control::name_file(file, {path.data(), path.size()});
    control::close_file(file);
    return error;
}
std::string contents(std::string_view path) {
    const int file = control::open_file({path.data(), path.size()});
    if (file < 0)
        return "nothing";
    std::string bytes(control::length_of(static_cast<unsigned>(file)), ' ');
    if (control::read_file(static_cast<unsigned>(file), 0, bytes.data(), bytes.size()) !=
        static_cast<Word>(bytes.size()))
        bytes = "an error";
    control::close_file(static_cast<unsigned>(file));
    return bytes;
}

void commit(int expected = kOk) {
    const int error = store().commit();
    mcpplibs::mtest::expect(error == expected) << "error" << error;
}

// All there is to see of the volume, as a text.
std::string told(Directory& directory, const std::string& path = "") {
    std::string all;
    for (const auto& [name, node] : directory.all()) {
        all += std::format("{}/{} {} {}{} {}", path, name, node->kind, int{node->writable},
                           int{node->executable}, node->modified);
        if (node->kind == kind::file) {
            Contents& contents = node.as<File>()->contents;
            Bytes bytes(contents.size());
            mcpplibs::mtest::expect(contents.read(0, bytes) == kOk);
            const std::string_view text(reinterpret_cast<const char*>(bytes.data()), bytes.size());
            all += std::format(" {} {:x}", bytes.size(), std::hash<std::string_view>{}(text));
        } else if (node->kind == kind::link) {
            all += " " + node.as<Link>()->target;
        }
        all += '\n';
        if (node->kind == kind::directory)
            all += told(*node.as<Directory>(), path + "/" + name);
    }
    return all;
}

// Work on a volume, of every kind there is, as chance has it.
class Work {
public:
    explicit Work(unsigned seed) : chance_(seed) {}

    void some(int steps) {
        for (int step = 0; step < steps; ++step)
            one();
    }
private:
    Size below(Size most) {
        return std::uniform_int_distribution<Size>(0, most - 1)(chance_);
    }
    std::string name() {
        return std::format("n{}", below(12));
    }
    Ref<Directory> directory() {
        Ref<Directory> at(&volume().root());
        for (Size depth = below(3); depth; --depth)
            if (Node* const next = at->find(name()); next && next->kind == kind::directory)
                at = Ref(static_cast<Directory*>(next));
        return at;
    }
    void write(File& file) {
        Bytes bytes(below(4) ? below(3000) : below(200'000));
        for (std::byte& byte : bytes)
            byte = static_cast<std::byte>(chance_());
        const Size at = below(3) ? below(file.contents.size() + 1) : below(300'000);
        mcpplibs::mtest::expect(file.contents.write(at, bytes) == kOk);
        file.was_modified();
    }
    void one() {
        const Ref<Directory> in = directory();
        const std::string called = name();
        const Ref<Node> node(in->find(called));
        switch (below(9)) {
            case 0:
                if (!node)
                    in->add(called, made<Directory>());
                break;
            case 1:
                if (!node)
                    in->add(called, made<Link>(std::format("to/{}", below(1000))));
                break;
            case 2:
            case 3:
                if (!node) {
                    const Ref<File> file = made<File>();
                    write(*file);
                    in->add(called, file);
                    break;
                }
                [[fallthrough]];
            case 4:
            case 5:
                if (node && node->kind == kind::file)
                    write(*node.as<File>());
                break;
            case 6:
                if (node && node->kind == kind::file) {
                    File& file = *node.as<File>();
                    mcpplibs::mtest::expect(
                        file.contents.resize(below(file.contents.size() * 2 + 1)) == kOk);
                    file.was_modified();
                }
                break;
            case 7:
                // Another name for it, in place of its own or beside it.
                if (node && node->kind != kind::directory) {
                    if (below(2))
                        in->remove(called);
                    const Ref<Directory> other = directory();
                    const std::string to = name();
                    if (const Node* const there = other->find(to);
                        !there || there->kind != kind::directory)
                        other->add(to, node);
                } else if (node) {
                    node->executable = !node->executable;
                    node->was_changed();
                }
                break;
            case 8:
                if (node && (node->kind != kind::directory || node.as<Directory>()->empty()))
                    in->remove(called);
                break;
        }
    }
    std::mt19937 chance_;
};

// The volume as it was when each snapshot was taken.
using Moments = std::map<std::string, std::string>;

// Whether those and no others are there, each as the volume was then.
bool are_there(const Moments& moments, const Bytes& bytes) {
    Recorded medium(bytes);
    reopen(medium);
    std::set<std::string> names;
    for (const Store::Snapshot& snapshot : store().snapshots())
        names.insert(snapshot.name);
    if (!std::ranges::equal(names, moments | std::views::keys))
        return false;
    for (const auto& [name, is] : moments) {
        reopen(medium, kOk, name);
        if (told(volume().root()) != is)
            return false;
        // And it is the volume from then on, with all the snapshots there are.
        commit();
        reopen(medium);
        if (told(volume().root()) != is || store().snapshots().size() != moments.size())
            return false;
    }
    return true;
}

struct Finished {
    std::size_t done;  // how much of what was done it takes
    std::string is;
};

}  // namespace

static UTest cases{
    "store", [] {
        using namespace mcpplibs::mtest;
        using Kind = Recorded::Kind;

        "what was put there is there again"_test = [] {
            Recorded medium;
            reopen(medium);
            const std::string text = "what is kept";
            expect(put("/a/b/file", text, true) == kOk);
            expect(control::put_link({"/a/link", 7}, {"b/file", 6}) == kOk);
            commit();
            const std::string before = told(volume().root());
            reopen(medium);
            expect(told(volume().root()) == before);
            expect(contents("/a/link") == text);
            // It is read when it is asked for, and not before.
            const Size reads = medium.reads;
            reopen(medium);
            expect(control::file_size({"/a/b/file", 9}) == 12);
            const Size opening = medium.reads - reads;
            expect(contents("/a/b/file") == text);
            expect(medium.reads - reads == opening + 1);
        };

        "wherever the writing is cut off, one whole moment is there"_test = [] {
            for (const unsigned seed : {1u, 2u, 3u}) {
                // A log that is begun anew often, and memory for less than there is.
                store().least_log(16 << 10);
                volume().limit(Size{2} << 20);
                Recorded medium;
                reopen(medium);
                Work work(seed);
                std::vector<Finished> finished{{0, ""}};
                for (int round = 0; round < 60; ++round) {
                    work.some(12);
                    commit();
                    finished.push_back({medium.done.size(), told(volume().root())});
                }
                const std::vector<Recorded::Done> done = std::move(medium.done);
                std::mt19937 chance(seed);
                Bytes settled;  // what outlasts, whatever happens
                std::size_t flushed = 0;
                std::size_t wrong = 0;
                for (std::size_t cut = 0; cut <= done.size(); ++cut) {
                    // What was not flushed is there, is not, or is there in part.
                    for (int sort = 0; sort < 4; ++sort) {
                        Bytes bytes = settled;
                        for (std::size_t at = flushed; at < cut; ++at) {
                            const Recorded::Done& one = done[at];
                            if (one.kind == Kind::resize) {
                                bytes.resize(one.at);
                                continue;
                            }
                            const bool is_last = at + 1 == cut;
                            if (sort == 1 || (sort == 2 && chance() % 2))
                                continue;
                            const std::size_t size = sort == 3 && is_last
                                                         ? chance() % (one.bytes.size() + 1)
                                                         : one.bytes.size();
                            std::copy_n(one.bytes.begin(), size,
                                        bytes.begin() + static_cast<std::ptrdiff_t>(one.at));
                        }
                        Recorded again(std::move(bytes));
                        store().close();
                        volume().clear();
                        const int error = store().open(again, Size{1} << 30, false);
                        std::size_t last = 0;
                        while (last + 1 < finished.size() && finished[last + 1].done <= cut)
                            ++last;
                        const std::string is =
                            error ? std::format("error {}", error) : told(volume().root());
                        if (is != finished[last].is &&
                            (last + 1 == finished.size() || is != finished[last + 1].is))
                            ++wrong;
                        if (flushed == cut)
                            break;
                    }
                    if (cut < done.size() && done[cut].kind == Kind::flush) {
                        for (; flushed < cut; ++flushed) {
                            const Recorded::Done& one = done[flushed];
                            if (one.kind == Kind::resize)
                                settled.resize(one.at);
                            else
                                std::ranges::copy(one.bytes,
                                                  settled.begin() +
                                                      static_cast<std::ptrdiff_t>(one.at));
                        }
                        ++flushed;
                    }
                }
                expect(wrong == 0) << "of" << done.size() << "cuts," << wrong << "were not whole";
            }
            store().least_log(Size{4} << 20);
            volume().limit(Size{512} << 20);
        };

        "work goes on after a cut as it would have"_test = [] {
            store().least_log(16 << 10);
            Recorded medium;
            reopen(medium);
            Work work(7);
            for (int round = 0; round < 40; ++round) {
                work.some(10);
                commit();
                const std::string before = told(volume().root());
                reopen(medium);
                expect(told(volume().root()) == before);
            }
            store().least_log(Size{4} << 20);
        };

        "it is whole however often it is cut off, whatever of the last writing is there"_test = [] {
            // Of what was not flushed each thing is there or is not, the length of the
            // medium as well.
            std::size_t wrong = 0;
            for (unsigned seed = 1; seed <= 40; ++seed) {
                store().least_log(8 << 10);
                auto medium = std::make_unique<Recorded>();
                reopen(*medium);
                Work work(seed);
                std::mt19937 chance(seed);
                for (int round = 0; round < 150; ++round) {
                    const std::string before = told(volume().root());
                    const Bytes settled = medium->now;
                    medium->done.clear();
                    if (chance() % 16 == 0) {
                        const std::string much((3 << 20) + chance() % 1000, 'm');
                        expect(put("/much", much) == kOk);
                    } else {
                        work.some(1 + static_cast<int>(chance() % 3));
                    }
                    commit();
                    const std::string after = told(volume().root());
                    const std::vector<Recorded::Done>& done = medium->done;
                    const std::size_t cut = chance() % (done.size() + 1);
                    std::size_t flushed = cut;
                    while (flushed && done[flushed - 1].kind != Kind::flush)
                        --flushed;
                    Bytes bytes = settled;
                    Size length = bytes.size();
                    for (std::size_t at = 0; at < cut; ++at) {
                        const Recorded::Done& one = done[at];
                        const bool is_there = at < flushed || chance() % 2;
                        if (one.kind == Kind::resize) {
                            bytes.resize(std::max<Size>(bytes.size(), one.at));
                            length = is_there ? one.at : length;
                        } else if (is_there) {
                            std::ranges::copy(one.bytes,
                                              bytes.begin() + static_cast<std::ptrdiff_t>(one.at));
                            length = std::max<Size>(length, one.at + one.bytes.size());
                        }
                    }
                    bytes.resize(length);
                    auto next = std::make_unique<Recorded>(std::move(bytes));
                    store().close();
                    volume().clear();
                    const int error = store().open(*next, Size{1} << 30, false);
                    const std::string is =
                        error ? std::format("error {}", error) : told(volume().root());
                    medium = std::move(next);
                    if (is != before && is != after && (round || !is.empty())) {
                        ++wrong;
                        std::println("seed {} round {}: {}", seed, round, is.substr(0, 60));
                        break;
                    }
                }
            }
            expect(wrong == 0) << wrong << "were not whole";
            store().close();
            volume().clear();
            store().least_log(Size{4} << 20);
        };

        "room that is no longer needed is used again"_test = [] {
            store().least_log(16 << 10);
            Recorded medium;
            reopen(medium);
            const std::string text(1 << 20, 'x');
            for (int round = 0; round < 100; ++round) {
                expect(put("/same", text) == kOk);
                commit();
            }
            expect(medium.now.size() < (Size{12} << 20)) << medium.now.size();
            store().least_log(Size{4} << 20);
        };

        "a medium with no more room is said to have none, and has room again"_test = [] {
            Recorded medium;
            reopen(medium);
            const std::string text(4 << 20, 'x');
            expect(put("/one", text) == kOk);
            commit();
            const std::string before = told(volume().root());
            medium.room = medium.now.size() + 4096;
            expect(put("/two", text) == kOk);
            commit(kNoSpace);
            const std::string both = told(volume().root());
            // Nothing of it was written, and nothing is lost while the machine is there.
            Recorded other(medium.now);
            reopen(other);
            expect(told(volume().root()) == before);
            reopen(medium);
            medium.room = Size{1} << 30;
            expect(put("/two", text) == kOk);
            commit();
            expect(both.size() == told(volume().root()).size());
        };

        "the room of what was removed is there for the next, where there is no other"_test = [] {
            Recorded medium;
            store().close();
            volume().clear();
            expect(store().open(medium, Size{24} << 20, false) == kOk);
            const std::string text(8 << 20, 'x');
            for (int round = 0; round < 5; ++round) {
                expect(put("/one", text) == kOk);
                commit();
                // One that is still open has its room until it is closed.
                const int open = control::open_file({"/one", 4});
                expect(control::remove({"/one", 4}) == kOk);
                commit();
                expect(put("/two", text) == kOk);
                commit(kNoSpace);
                control::close_file(static_cast<unsigned>(open));
                commit();
                expect(contents("/two") == text);
                expect(control::remove({"/two", 4}) == kOk);
                commit();
            }
        };

        "a file is put in pieces, more of it than is held in memory"_test = [] {
            Recorded medium;
            reopen(medium);
            volume().limit(Size{4} << 20);
            expect(put("/file", "before") == kOk);
            commit();
            const Size taken = store().taken();
            std::string whole;
            const auto pieces = [&](unsigned file, int count) {
                for (int index = 0; index < count; ++index) {
                    const std::string piece((1 << 20) + index, static_cast<char>('a' + index));
                    expect(control::add_to_file(file, {piece.data(), piece.size()}) == kOk);
                    whole += piece;
                    commit();
                }
            };
            const unsigned file = control::new_file(false);
            pieces(file, 10);
            // Nobody finds it, and a volume that is opened again does not have it.
            expect(contents("/file") == "before");
            const std::string is = told(volume().root());
            control::close_file(file);
            commit();
            expect(told(volume().root()) == is);
            expect(store().taken() < taken + (Size{1} << 20)) << store().taken();
            // One is under way as the log is begun anew, and all of it is there in the end.
            store().least_log(256);
            whole.clear();
            const unsigned again = control::new_file(false);
            pieces(again, 10);
            Recorded cut(medium.now);
            expect(control::name_file(again, {"/file", 5}) == kOk);
            control::close_file(again);
            commit();
            expect(contents("/file") == whole);
            reopen(medium);
            expect(contents("/file") == whole);
            reopen(cut);
            expect(contents("/file") == "before");
            expect(store().taken() < taken + (Size{1} << 20)) << store().taken();
            store().least_log(Size{4} << 20);
            volume().limit(Size{512} << 20);
        };

        "a file is as long as there is room for its parts"_test = [] {
            Recorded medium;
            reopen(medium);
            volume().limit(Size{8} << 20);
            const Size before = volume().used();
            {
                const Ref<File> file = made<File>();
                expect(file->contents.resize(Contents::kLongest) == kNoSpace);
                expect(file->contents.resize(Contents::kLongest + 1) == kNoSpace);
                expect(file->contents.size() == 0);
                expect(file->contents.resize(Size{1} << 32) == kOk);
                const std::byte one{1};
                expect(file->contents.write(Size{1} << 32, {&one, 1}) == kOk);
                std::byte back{};
                expect(file->contents.read(Size{1} << 32, {&back, 1}) == kOk);
                expect(back == one);
            }
            commit();  // which held the file until now
            expect(volume().used() == before);
            volume().limit(Size{512} << 20);
        };

        "the keeper renames and removes names, and puts nothing over a directory"_test = [] {
            Recorded medium;
            reopen(medium);
            expect(put("/a/file", "one") == kOk);
            expect(control::put_link({"/a/link", 7}, {"file", 4}) == kOk);
            expect(put("/a", "two") == kIsDirectory);
            expect(control::put_link({"/a", 2}, {"file", 4}) == kIsDirectory);
            expect(control::rename({"/a/file", 7}, {"/a/file", 7}) == kOk);
            expect(control::file_size({"/a/link", 7}) == 3);
            expect(control::rename({"/a/file", 7}, {"/a", 2}) == kIsDirectory);
            expect(control::rename({"/a/link", 7}, {"/a/other", 8}) == kOk);
            expect(control::file_size({"/a/other", 8}) == 3);
            expect(control::remove({"/a/other", 8}) == kOk);
            expect(control::file_size({"/a/file", 7}) == 3);
        };

        "the keeper goes through a directory, and says what was used last"_test = [] {
            Recorded medium;
            reopen(medium);
            expect(put("/a/one", "1") == kOk);
            expect(put("/a/other", "22") == kOk);
            expect(control::put_directory({"/a/inner", 8}) == kOk);
            expect(control::put_link({"/a/link", 7}, {"one", 3}) == kOk);
            std::string all;
            std::map<std::string, Size> modified;
            const auto look = [&] {
                all.clear();
                std::array<char, 16> name{};
                control::Entry entry{};
                for (std::size_t size = 0;
                     (size = control::entry_after({"/a", 2}, {name.data(), size}, name.data(),
                                                  name.size(), entry));) {
                    const std::string called(name.data(), size);
                    all += std::format("{} {} {}, ", called, entry.kind, entry.size);
                    modified[called] = entry.modified;
                }
            };
            look();
            expect(all == "inner 2 0, link 3 0, one 1 1, other 1 2, ") << all;
            expect(control::touch({"/a/one", 6}) == kOk);
            look();
            expect(gt(modified["one"], modified["other"]));
            expect(control::touch({"/a/none", 7}) == kNotFound);
            std::array<char, 2> little{};
            control::Entry entry{};
            expect(control::entry_after({"/a", 2}, {}, little.data(), 2, entry) == 5u);
            expect(control::entry_after({"/a/one", 6}, {}, little.data(), 2, entry) == 0u);
            expect(control::entry_after({"/none", 5}, {}, little.data(), 2, entry) == 0u);
        };

        "a snapshot is the volume as it was, whatever is done after"_test = [] {
            Recorded medium;
            store().close();
            expect(store().take_snapshot("early") == kNotSupported);
            reopen(medium);
            expect(put("/a/file", "one") == kOk);
            expect(store().take_snapshot("") == kInvalid);
            expect(store().take_snapshot("before") == kOk);
            expect(store().take_snapshot("before") == kExists);
            expect(store().remove_snapshot("before") == kNotFound);
            expect(store().snapshots().empty());
            commit();
            expect(store().take_snapshot("before") == kExists);
            expect(store().snapshots().size() == 1);
            const std::string before = told(volume().root());
            expect(put("/a/file", "two") == kOk);
            expect(put("/b", "more") == kOk);
            commit();
            const std::string after = told(volume().root());
            reopen(medium);
            expect(told(volume().root()) == after);
            reopen(medium, kNotFound, "other");
            // Nothing is changed by looking at it, before something is written.
            reopen(medium, kOk, "before");
            expect(told(volume().root()) == before);
            expect(contents("/a/file") == "one");
            reopen(medium);
            expect(told(volume().root()) == after);
            reopen(medium, kOk, "before");
            commit();
            reopen(medium);
            expect(told(volume().root()) == before);
            expect(store().snapshots().size() == 1);
        };

        "snapshots are taken, gone back to and removed in any order"_test = [] {
            for (unsigned seed = 1; seed <= 12; ++seed) {
                store().least_log(8 << 10);
                Recorded medium;
                reopen(medium);
                Work work(seed);
                std::mt19937 chance(seed);
                Moments moments;
                for (int round = 0; round < 120; ++round) {
                    work.some(1 + static_cast<int>(chance() % 8));
                    const std::string name = std::format("s{}", chance() % 6);
                    const bool is_there = moments.contains(name);
                    switch (chance() % 6) {
                        case 0:
                        case 1:
                            expect(store().take_snapshot(name) == (is_there ? kExists : kOk));
                            if (!is_there)
                                moments[name] = told(volume().root());
                            break;
                        case 2:
                            expect(store().remove_snapshot(name) == (is_there ? kOk : kNotFound));
                            moments.erase(name);
                            break;
                        case 3:
                            if (is_there) {
                                commit();
                                reopen(medium, kOk, name);
                                expect(told(volume().root()) == moments[name]);
                            }
                            break;
                        default:
                            break;
                    }
                    commit();
                    if (chance() % 10 == 0) {
                        const std::string now = told(volume().root());
                        expect(are_there(moments, medium.now))
                            << "seed" << seed << "round" << round;
                        reopen(medium);
                        expect(told(volume().root()) == now);
                    }
                }
            }
            store().least_log(Size{4} << 20);
        };

        "wherever the writing is cut off, every snapshot is whole"_test = [] {
            std::size_t wrong = 0;
            for (unsigned seed = 1; seed <= 24; ++seed) {
                store().least_log(8 << 10);
                auto medium = std::make_unique<Recorded>();
                reopen(*medium);
                Work work(seed);
                std::mt19937 chance(seed);
                Moments moments;
                for (int round = 0; round < 60; ++round) {
                    const Bytes settled = medium->now;
                    const std::string before = told(volume().root());
                    const Moments had = moments;
                    medium->done.clear();
                    std::string is = before;
                    const std::string name = std::format("s{}", chance() % 4);
                    if (chance() % 5 == 0 && moments.contains(name)) {
                        reopen(*medium, kOk, name);  // and the next writing is the first of it
                        is = moments[name];
                    } else {
                        work.some(1 + static_cast<int>(chance() % 4));
                        is = told(volume().root());
                        if (!moments.contains(name)) {
                            expect(store().take_snapshot(name) == kOk);
                            moments[name] = is;
                        } else if (chance() % 2) {
                            expect(store().remove_snapshot(name) == kOk);
                            moments.erase(name);
                        }
                    }
                    commit();
                    // Of what was not flushed each thing is there or is not.
                    const std::vector<Recorded::Done>& done = medium->done;
                    const std::size_t cut = chance() % (done.size() + 1);
                    std::size_t flushed = cut;
                    while (flushed && done[flushed - 1].kind != Kind::flush)
                        --flushed;
                    Bytes bytes = settled;
                    for (std::size_t at = 0; at < cut; ++at) {
                        const Recorded::Done& one = done[at];
                        if (one.kind == Kind::resize)
                            bytes.resize(std::max<Size>(bytes.size(), one.at));
                        else if (one.kind == Kind::write && (at < flushed || chance() % 2))
                            std::ranges::copy(one.bytes,
                                              bytes.begin() + static_cast<std::ptrdiff_t>(one.at));
                    }
                    auto next = std::make_unique<Recorded>(bytes);
                    reopen(*next);
                    const bool is_after = told(volume().root()) == is;
                    const bool is_before = told(volume().root()) == before;
                    const bool has_after = (is_after || is_before) && are_there(moments, bytes);
                    const bool has_before = (is_after || is_before) && are_there(had, bytes);
                    if (!has_after && !has_before) {
                        ++wrong;
                        std::println("seed {} round {}: after {} before {}", seed, round, is_after,
                                     is_before);
                        break;
                    }
                    moments = has_after ? moments : had;
                    medium = std::move(next);
                    reopen(*medium);
                }
            }
            expect(wrong == 0) << wrong << "were not whole";
            store().close();
            volume().clear();
            store().least_log(Size{4} << 20);
        };

        "what only snapshots have is free once they are removed"_test = [] {
            store().least_log(64 << 10);
            Recorded medium;
            reopen(medium);
            const std::string text(3 << 20, 'x');
            expect(put("/file", text) == kOk);
            commit();
            const Size alone = store().taken();
            for (const std::string name : {"one", "two", "three"}) {
                expect(store().take_snapshot(name) == kOk);
                commit();
                expect(put("/file", std::string(3 << 20, name[0])) == kOk);
                commit();
            }
            expect(store().taken_by_snapshots() >= 3 * text.size());
            expect(store().taken() >= alone + 3 * text.size());
            expect(store().remove_snapshot("two") == kOk);
            commit();
            expect(store().taken() < alone + 3 * text.size()) << store().taken();
            reopen(medium);
            expect(store().snapshots().size() == 2);
            expect(store().remove_snapshot("one") == kOk);
            expect(store().remove_snapshot("three") == kOk);
            commit();
            commit();
            expect(store().snapshots().empty());
            expect(store().taken_by_snapshots() == 0);
            expect(store().taken() < alone + (Size{1} << 20)) << alone << store().taken();
            store().least_log(Size{4} << 20);
        };

        "where there is no more room, the removal of a snapshot makes some"_test = [] {
            Recorded medium;
            store().close();
            volume().clear();
            constexpr Size kMost = Size{32} << 20;
            const auto text = [](Size mib, char byte) { return std::string(mib << 20, byte); };
            expect(store().open(medium, kMost, false) == kOk);
            expect(put("/file", text(8, 'x')) == kOk);
            expect(store().take_snapshot("full") == kOk);
            commit();
            expect(put("/file", text(8, 'y')) == kOk);
            commit();
            const std::string before = told(volume().root());
            // Written over in its place, so that what it had is replaced and the file is not.
            File& file = static_cast<File&>(*volume().root().find("file"));
            expect(file.contents.write(0, Bytes(8 << 20, std::byte{'z'})) == kOk);
            file.was_modified();
            expect(put("/more", text(4, 'm')) == kOk);
            commit(kNoSpace);
            const Bytes begun = medium.now;
            medium.done.clear();
            expect(store().remove_snapshot("full") == kOk);
            expect(store().take_snapshot("next") == kOk);
            commit();
            expect(contents("/more") == text(4, 'm'));
            const std::string is = told(volume().root());
            reopen(medium);
            expect(told(volume().root()) == is);
            expect(store().snapshots().size() == 1);
            reopen(medium, kOk, "next");
            expect(told(volume().root()) == is);
            // Until all of it is written the volume is the one before, though the room of the
            // snapshot was used again.
            Recorded cut(begun);
            for (std::size_t at = 0; at < medium.done.size(); ++at) {
                const Recorded::Done& one = medium.done[at];
                if (one.kind == Kind::resize)
                    cut.resize(one.at);
                else if (one.kind == Kind::write)
                    cut.write(one.at, one.bytes);
                if (at % 16 && one.kind != Kind::flush)
                    continue;
                reopen(cut);
                const std::string found = told(volume().root());
                expect(found == before || found == is) << "cut at" << at;
            }
        };

        "one is of one moment while files are being written"_test = [] {
            Recorded medium;
            store().close();
            volume().clear();
            expect(store().open(medium, Size{1} << 30, true) == kOk);
            std::thread worker([] { store().run(); });
            constexpr int kSnapshots = 12;
            std::atomic<bool> ends = false;
            // The second file never has more than the first, and never lacks more than one of it.
            std::thread writer([&] {
                for (int count = 1; !ends; ++count) {
                    const std::string text = std::to_string(count);
                    put("/first", text);
                    put("/second", text);
                }
            });
            const auto settled = [] {
                const Size ticket = [] {
                    const Outside lock;
                    return store().ask();
                }();
                for (;; std::this_thread::yield()) {
                    const Outside lock;
                    if (store().settled() >= ticket)
                        return store().refusal();
                }
            };
            for (int number = 0; number < kSnapshots; ++number) {
                const std::string name = std::to_string(number);
                expect(control::take_snapshot({name.data(), name.size()}) == kOk);
                expect(settled() == kOk);
                std::array<char, 8> called{};
                Size taken = 0;
                expect(control::snapshot(static_cast<unsigned>(number), called.data(),
                                         called.size(), taken) == name.size());
                expect(std::string_view(called.data()) == name);
                expect(taken != 0);
            }
            ends = true;
            writer.join();
            store().finish();
            worker.join();
            int before = 0;
            for (int number = 0; number < kSnapshots; ++number) {
                reopen(medium, kOk, std::to_string(number));
                const auto count = [](std::string_view path) {
                    const std::string text = contents(path);
                    int value = 0;
                    std::from_chars(text.data(), text.data() + text.size(), value);
                    return value;
                };
                const int first = count("/first"), second = count("/second");
                expect(first == second || first == second + 1) << first << second;
                expect(first >= before) << before << first;
                before = first;
            }
        };

        "a snapshot is a volume of its own on another medium"_test = [] {
            store().least_log(16 << 10);
            Recorded medium;
            reopen(medium);
            Work work(5);
            work.some(60);
            expect(store().take_snapshot("early") == kOk);
            commit();
            work.some(60);
            expect(store().take_snapshot("begun twice") == kOk);
            const std::string is = told(volume().root());
            commit();
            for (int round = 0; round < 20; ++round) {
                work.some(10);
                commit();
            }
            const std::string now = told(volume().root());
            Recorded other;
            expect(store().copy_snapshot("another", other) == kNotFound);
            expect(store().copy_snapshot("begun twice", other) == kOk);
            expect(store().copy_snapshot("begun twice", other) == kExists);
            expect(told(volume().root()) == now);
            reopen(other);
            expect(told(volume().root()) == is);
            expect(store().snapshots().empty());
            work.some(20);
            commit();
            const std::string apart = told(volume().root());
            reopen(medium);
            expect(told(volume().root()) == now);
            reopen(other);
            expect(told(volume().root()) == apart);
            store().least_log(Size{4} << 20);
        };

        "a volume that has no snapshot is read by who knows none"_test = [] {
            Recorded medium;
            reopen(medium);
            expect(put("/file", "one") == kOk);
            const auto form = [&] {
                // The one of the two superblocks that counts.
                std::array<std::uint32_t, 12> first, second;
                std::memcpy(first.data(), medium.now.data(), sizeof first);
                std::memcpy(second.data(), medium.now.data() + Store::kUnit, sizeof second);
                return first[4] > second[4] ? first[2] : second[2];
            };
            commit();
            expect(form() == 1u);
            expect(store().take_snapshot("one") == kOk);
            commit();
            expect(form() == 2u);
            reopen(medium);
            expect(store().remove_snapshot("one") == kOk);
            commit();
            expect(form() == 1u);
        };

        "what is no volume is not taken for one, and is left as it is"_test = [] {
            Recorded other(Bytes(20'000, std::byte{7}));
            reopen(other, kInvalid);
            expect(other.done.empty());
            store().close();
            volume().clear();
        };
    }};
