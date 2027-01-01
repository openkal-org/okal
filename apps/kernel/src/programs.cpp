module kernel.programs;
import mcpplibs.openarch;
import openkal.random;
import openkal.stream;
import openkal.task;
import openkal.time;
import okal.library;
import kernel.console;
import kernel.entries;
import kernel.files;
import kernel.heap;
import kernel.names;
import kernel.pages;
import kernel.space;
import okal;
import okal.base;

namespace kernel::programs {

namespace {

using okal::Size;
using okal::Word;

std::map<unsigned, std::unique_ptr<AddressSpace>>& spaces() {
    static auto* const all = new std::map<unsigned, std::unique_ptr<AddressSpace>>;
    return *all;
}

// What is given to programs lies below this; the kernel's entries lie above.
constexpr Size kPrograms = AddressSpace::kLimit / 2;

constexpr Size whole(Size size) {
    return (size + kPage - 1) / kPage * kPage;
}

// So much is free, or is once the files' pages are gone that no program has.
bool is_there_memory(Size size) {
    return size <= Pages::free() || (let_go_filed() && size <= Pages::free());
}

AddressSpace* space_of(unsigned program) {
    const auto found = spaces().find(program);
    return found == spaces().end() ? nullptr : found->second.get();
}

// A task of the base that runs one of a program. A call from the program's code into it, which
// the kernel makes while the program calls the kernel, has registers of its own.
struct Runner {
    unsigned slot;
    unsigned program;
    AddressSpace* space;
    struct alignas(64) State {
        std::array<std::byte, 3072> bytes;
    };
    // The kernel's own stack is used further with each of them.
    static constexpr std::size_t kDeepest = 16;
    std::vector<std::unique_ptr<State>> states;
    std::size_t depth = 0;
    // In the call that goes on, memory of the program was to be used that has no page.
    bool lacked = false;

    // Null where there is no memory for them. Those of the first are there from the beginning.
    void* deeper() {
        if (depth == states.size()) {
            std::unique_ptr<State> state(new (std::nothrow) State);
            if (!state)
                return nullptr;
            states.push_back(std::move(state));
        }
        return states[depth++]->bytes.data();
    }
};

// The memory of whoever runs next; the keeper needs none of its own.
void turn_to(base::Task& next) {
    if (next.owner)
        static_cast<Runner*>(next.owner)->space->use();
}

// Of the function that is called in the program.
arch::user_register argument(int which) {
    return static_cast<arch::user_register>(std::to_underlying(arch::user_register::argument) +
                                            which);
}

// Those that have a slot of the kernel's.
std::array<base::Task*, okal::kTasks + 1>& in_slots() {
    static std::array<base::Task*, okal::kTasks + 1> all{};
    return all;
}

Runner* here() {
    return static_cast<Runner*>(base::running().owner);
}

AddressSpace& own() {
    return *here()->space;
}

// --- what is done later

std::deque<std::function<void()>>& asked() {
    static auto* const all = new std::deque<std::function<void()>>;
    return *all;
}
std::uint32_t g_asked = 0;

// --- the end of a task

// The program and its last task are over: its memory goes back.
void forget(unsigned program) {
    const AddressSpace* const space = space_of(program);
    if (!space || !space->over || space->tasks)
        return;
    AddressSpace::use_none();
    // Others run while it goes, and nobody finds it any more.
    spaces().extract(program);
    okal::control::forget(program);
}

[[noreturn]] void end_here() {
    Runner* const runner = here();
    const unsigned program = runner->program;
    in_slots()[runner->slot] = nullptr;
    --runner->space->tasks;
    base::running().owner = nullptr;
    delete runner;
    forget(program);
    base::end();
}

// Its code did what it may not.
[[noreturn]] void fail(int cause) {
    okal::control::failed(here()->slot, cause);
    end_here();
}

// Said on the machine's console, for nobody else knows where it was.
std::string name_here() {
    std::array<char, 200> image;
    return {image.data(),
            std::min(image.size(),
                     okal::control::led_to(here()->program, image.data(), image.size()))};
}
void report(const arch::trap_frame& why, const void* state) {
    say(name_here(), " failed at ", Hex{why.pc}, ", address ", Hex{why.addr}, ", stack ",
        Hex{arch::get(state, arch::user_register::stack)}, ", trap ", why.cause);
}

int cause_of(arch::trap_kind trap) {
    switch (trap) {
        case arch::trap_kind::page_fault:
        case arch::trap_kind::unaligned:
            return okal::cause::memory;
        case arch::trap_kind::breakpoint:
        case arch::trap_kind::illegal:
            return okal::cause::illegal;
        default:
            return okal::cause::arithmetic;
    }
}

// --- calls

// Each function is given so many arguments, whether it has them or not, and the address of those
// that follow.
constexpr unsigned kArguments = 8;

// How far from a caller's stack those are: behind where the call returns to, and what of the eight
// is not in registers.
Size further() {
    const auto registers = static_cast<unsigned>(arch::user_arguments());
    return static_cast<Size>(arch::user_stack_arguments()) +
           (kArguments > registers ? kArguments - registers : 0) * sizeof(Word);
}

// What a program calls.
Word call(const okal::names::Name& name, const void* state) {
    std::array<Word, kArguments> arguments{};
    const auto registers = static_cast<unsigned>(arch::user_arguments());
    const Size stack = arch::get(state, arch::user_register::stack) +
                       static_cast<Size>(arch::user_stack_arguments());
    for (unsigned at = 0; at < kArguments; ++at)
        if (at < registers)
            arguments[at] = static_cast<Word>(arch::argument(state, static_cast<int>(at)));
    // A call that has fewer finds whatever lies there, and does not look at it.
    if (registers < kArguments)
        own().read(&arguments[registers], stack, (kArguments - registers) * sizeof(Word));
    const Size others = arch::get(state, arch::user_register::stack) + further();
    const auto [a, b, c, d, e, f, g, h] = arguments;
    return name.function(a, b, c, d, e, f, g, h, static_cast<Word>(others));
}

using Reached = AddressSpace::Reached;

// Uses the program's memory so, and once more where there was no page for it and files had some.
Reached reached(const std::invocable auto& use) {
    const Reached first = use();
    return first == Reached::no_memory && let_go_filed() ? use() : first;
}

// A page is there now that was not, or not so; with the lock, for it may be a file's.
Reached mend(Size address) {
    const okal::Outside lock(here()->slot);
    return reached([&] { return own().mend(address); });
}

// What the kernel does with it for a call of the program.
bool is_reached(const std::invocable auto& use) {
    const Reached how = reached(use);
    here()->lacked |= how == Reached::no_memory;
    return how == Reached::yes;
}

// Goes on with the program until the call that began here returns.
Word run(void* state) {
    for (;;) {
        base::before_program();
        arch::trap_frame why{};
        arch::run_user(state, why);
        switch (arch::kind_of(why)) {
            case arch::trap_kind::call:
                {
                    const Size number = arch::get(state, arch::user_register::number);
                    if (number == entries::kReturned)
                        return static_cast<Word>(arch::get(state, arch::user_register::argument));
                    if (number >= kNames.size())
                        fail(okal::cause::illegal);
                    arch::set(state, arch::user_register::result,
                              static_cast<Size>(call(kNames[number], state)));
                    break;
                }
            case arch::trap_kind::interrupt:
                base::interrupted(why);
                if (own().over)
                    okal::port::leave();
                break;
            case arch::trap_kind::page_fault:
                switch (mend(why.addr)) {
                    case Reached::yes:
                        continue;
                    case Reached::no_memory:
                        say(name_here(), " is ended, for there is no memory for it at ",
                            Hex{why.addr});
                        fail(okal::cause::ended);
                    case Reached::not_allowed:
                        break;
                }
                [[fallthrough]];
            default:
                report(why, state);
                fail(cause_of(arch::kind_of(why)));
        }
    }
}

// --- programs

void begin_task(void* given) {
    auto* const runner = static_cast<Runner*>(given);
    base::running().owner = runner;
    runner->space->use();
    okal::control::run(runner->slot);
    okal::port::leave();
}

// What is ready to run a task of a program, before there is one.
struct Drop {
    void operator()(base::Task* task) const {
        delete static_cast<Runner*>(task->argument);
        base::drop(*task);
    }
};
using Ready = std::unique_ptr<base::Task, Drop>;

Ready ready(unsigned program, AddressSpace& space) {
    // The suite uses 10 KiB at most, and calls within calls half a KiB each.
    constexpr Size kStack = Size{32} << 10;
    if (heap::is_short())
        return {};
    auto runner = std::make_unique<Runner>(Runner{.program = program, .space = &space});
    if (!runner->deeper())
        return {};
    runner->depth = 0;
    Ready task(base::make(begin_task, runner.get(), kStack));
    if (task)
        runner.release();
    return task;
}

void start(Ready task, unsigned slot) {
    auto& runner = *static_cast<Runner*>(task->argument);
    runner.slot = slot;
    in_slots()[slot] = task.get();
    ++runner.space->tasks;
    base::start(*task);
    base::let_go(*task.release());
}

// What is put into a program's memory as it is: its own file, or the loader, which reads that.
struct Whole {
    Size size;
    std::function<bool(Size at, std::span<std::byte> to)> read;
};

Whole own_file(unsigned program) {
    return {okal::control::program_file_size(program), [program](Size at, std::span<std::byte> to) {
                return okal::control::read_program_file(program, at, to.data(), to.size()) ==
                       static_cast<Word>(to.size());
            }};
}

std::span<const std::byte> g_loader;

Whole loader() {
    return {g_loader.size(), [](Size at, std::span<std::byte> to) {
                std::ranges::copy(g_loader.subspan(at, to.size()), to.begin());
                return true;
            }};
}

// An image of openkal for this processor, or several in an archive: more is the loader's to tell.
bool is_image(unsigned program) {
    constexpr std::string_view kElf = "\177ELF", kMark("\0OPENKAL", 8), kArchive = "PK\3\4";
#if defined(__x86_64__)
    constexpr unsigned char kProcessor = 62;
#elif defined(__aarch64__)
    constexpr unsigned char kProcessor = 183;
#elif defined(__riscv)
    constexpr unsigned char kProcessor = 243;
#endif
    std::array<char, 20> head{};
    okal::control::read_program_file(program, 0, head.data(), head.size());
    const std::string_view text(head.data(), head.size());
    return text.starts_with(kArchive) ||
           (text.starts_with(kElf) && text.substr(8).starts_with(kMark) &&
            static_cast<unsigned char>(text[18]) == kProcessor);
}

// The file, where it is to lie; the error where it cannot be.
int place(const Whole& file, AddressSpace& space, Flat& flat) {
    const Size size = file.size;
    if (size < sizeof flat || !file.read(0, std::as_writable_bytes(std::span(&flat, 1))) ||
        flat.magic != Flat::kMagic)
        return okal::kNotProgram;
    const auto is_whole = [](Size address) { return address % kPage == 0; };
    if (!is_whole(flat.base) || !is_whole(flat.writable) || !is_whole(flat.end) || !flat.base ||
        flat.writable < flat.base || flat.filed < flat.base || flat.end < flat.writable ||
        flat.end < flat.filed || flat.end > kPrograms || flat.filed - flat.base > size ||
        flat.table < flat.base || flat.table > flat.end - sizeof(Size))
        return okal::kNotProgram;
    space.provide(flat.base, flat.end - flat.base);
    std::array<std::byte, 16384> some;
    for (Size at = flat.base; at < flat.filed; at += some.size()) {
        const Size now = std::min<Size>(some.size(), flat.filed - at);
        if (!file.read(at - flat.base, std::span(some).first(now)) ||
            space.write(at, some.data(), now) != Reached::yes)
            return okal::kNoMemory;
    }
    const Size table = entries::table();
    if (space.write(flat.table, &table, sizeof table) != Reached::yes)
        return okal::kNoMemory;
    if (flat.writable != flat.base)
        space.protect(flat.base, flat.writable - flat.base, Rights::execute);
    return okal::kOk;
}

int try_begin(unsigned program) {
    auto space = AddressSpace::make();
    Ready task = space ? ready(program, *space) : Ready();
    if (!task)
        return okal::kNoMemory;
    Flat flat{};
    if (const int error = place(is_image(program) ? loader() : own_file(program), *space, flat))
        return error;
    entries::show(*space);
    const unsigned slot = okal::control::begin(program, flat.base, flat.end, flat.entry, kPrograms);
    if (!slot)
        return okal::kNoMemory;
    spaces().emplace(program, std::move(space));
    start(std::move(task), slot);
    return okal::kOk;
}

void begin_copy(unsigned program, unsigned from) {
    auto space = AddressSpace::make();
    Ready task = space ? ready(program, *space) : Ready();
    AddressSpace* const original = space_of(from);
    if (!original || !task)
        return void(okal::control::refused(program, okal::kNoMemory));
    // Others run meanwhile, and the original is there to the end of it.
    ++original->tasks;
    const bool is_copied = space->copy(*original);
    --original->tasks;
    forget(from);
    if (!is_copied)
        return void(okal::control::refused(program, okal::kNoMemory));
    const unsigned slot = okal::control::begin_copy(program);
    if (!slot)
        return void(okal::control::refused(program, okal::kNoMemory));
    spaces().emplace(program, std::move(space));
    start(std::move(task), slot);
}

// What programs wrote, as far as it goes to the keeper.
void hand_over() {
    std::array<char, 4096> some;
    unsigned outlet = 0;
    while (const std::size_t size = okal::control::output(some.data(), some.size(), outlet)) {
        kal_stream_write(kal_stdout(), some.data(), size);
        okal::control::taken(outlet, size);
    }
}

// Programs that the keeper waits for, and what they ended with.
std::map<unsigned, int>& ends() {
    static auto* const all = new std::map<unsigned, int>;
    return *all;
}

}  // namespace

void later(std::function<void()> what) {
    asked().push_back(std::move(what));
    ++g_asked;
    kal_task_wake(&g_asked, 1, nullptr);
}

void prepare(std::span<const std::byte> loader) {
    g_loader = loader;
    if (arch::user_bytes() > sizeof(Runner::State))
        heap::fail();
    base::on_switch(turn_to);
    in_slots()[okal::kPage] = &base::running();
    entries::begin();
}

int begin(unsigned program) {
    return try_begin(program);
}

int keep(unsigned program) {
    for (;;) {
        const std::uint32_t seen = g_asked;
        while (!asked().empty()) {
            const std::function<void()> what = std::move(asked().front());
            asked().pop_front();
            what();
        }
        if (const auto end = ends().find(program); end != ends().end())
            return end->second;
        kal_task_wait(&g_asked, seen, 0);
    }
}

}  // namespace kernel::programs

// --- what the kernel asks for -------------------------------------------------------------------

using namespace kernel;
using namespace kernel::programs;

namespace okal {

extern "C++" {

bool port::read(void* to, Size from, Size size) {
    return is_reached([&] { return own().read(to, from, size); });
}
bool port::write(Size to, const void* from, Size size) {
    return is_reached([&] { return own().write(to, from, size); });
}
bool port::clear(Size to, Size size) {
    return is_reached([&] { return own().clear(to, size); });
}
bool port::load(Size address, std::uint32_t& value) {
    std::uint32_t* word = nullptr;
    if (!is_reached([&] { return own().word(word, address, false); }))
        return false;
    value = std::atomic_ref(*word).load();
    return true;
}
bool port::has_lacked() {
    return std::exchange(here()->lacked, false);
}

// A page is taken as it is first touched. What is more than there is now is refused here, where
// the program is told of it; whoever asked for less and finds none later is ended.
bool port::provide(unsigned program, Size begin, Size size) {
    AddressSpace* const space = space_of(program);
    if (!space || size > kPrograms || begin > kPrograms - size || !is_there_memory(size))
        return false;
    if (size)
        space->provide(begin, whole(size));
    return true;
}
bool port::withdraw(unsigned program, Size begin, Size size) {
    AddressSpace* const space = space_of(program);
    if (space && size)
        space->withdraw(begin, whole(size));
    return true;
}
bool port::protect(unsigned program, Size begin, Size size, Rights rights) {
    AddressSpace* const space = space_of(program);
    return !size || (space && space->protect(begin, whole(size), rights));
}
bool port::map(unsigned program, Size begin, Size size, std::shared_ptr<Paged> from, Size at) {
    AddressSpace* const space = space_of(program);
    if (!space || begin % kPage || at % kPage)
        return false;
    space->map(begin, whole(size), std::move(from), at);
    return true;
}
bool port::is_short() {
    return heap::is_short();
}
bool port::memory(Size& all, Size& free) {
    all = Pages::all();
    free = Pages::free();
    return true;
}

Size port::monotonic() {
    return kal_time_monotonic();
}
Size port::wall() {
    return kal_time_wall();
}
Size port::granularity() {
    return kal_time_monotonic_granularity();
}
void port::random(void* to, Size size) {
    while (kal_random_fill(to, size) != kal_ok)
        kal_task_yield();
}
unsigned port::parallelism() {
    return static_cast<unsigned>(kal_task_parallelism());
}
unsigned port::cores() {
    return static_cast<unsigned>(kal_task_cores());
}

void port::wait(std::uint32_t& word, std::uint32_t expected, Size nanoseconds) {
    if (nanoseconds)
        kal_task_wait(&word, expected, nanoseconds == kForever ? 0 : nanoseconds);
}
void port::wake(std::uint32_t& word, unsigned count) {
    kal_task_wake(&word, count, nullptr);
}
void port::hasten(unsigned slot) {
    if (base::Task* const task = in_slots()[slot])
        base::hasten(*task);
}
unsigned port::claims() {
    return 3;
}
void port::claim(unsigned which) {
    constexpr base::Claim kClaims[] = {base::Claim::usual, base::Claim::low,
                                       base::Claim::background};
    base::claim(kClaims[which]);
}
void port::relax() {
    base::relax();
}

Word port::enter(Size address, Word first, Word second, Size stack) {
    Runner& runner = *here();
    if (runner.depth == Runner::kDeepest)
        fail(cause::memory);
    void* const state = runner.deeper();
    if (!state)
        fail(cause::ended);
    arch::init_user(state, entries::caller(), stack, address);
    arch::set(state, argument(1), static_cast<Size>(first));
    arch::set(state, argument(2), static_cast<Size>(second));
    const Word result = run(state);
    --runner.depth;
    return result;
}

Size port::beneath(Size arguments) {
    return arguments - further();
}

// A task's stack is as long as it was asked to be, and no call is handed on.
void port::resume(Size) {}
void port::deeper(unsigned, unsigned) {}

void port::leave() {
    control::over(here()->slot);
    end_here();
}

bool port::start(unsigned slot) {
    Ready task = ready(here()->program, own());
    if (!task)
        return false;
    kernel::programs::start(std::move(task), slot);
    return true;
}

void port::spawn(unsigned process) {
    later([process] {
        if (const int error = begin(process))
            control::refused(process, error);
    });
}
void port::copy(unsigned process) {
    later([process, from = here()->program] { begin_copy(process, from); });
}
void port::request(unsigned process) {
    later([process] { control::requested(process); });
}
void port::count(unsigned process, Size address) {
    AddressSpace* const space = space_of(process);
    std::uint32_t* word = nullptr;
    if (space && space->word(word, address, true) == Reached::yes)
        std::atomic_ref(*word).fetch_add(1);
}
void port::ended(unsigned process, int status, int terminated) {
    constexpr int kEnded = 128;
    if (AddressSpace* const space = space_of(process))
        space->over = true;
    later([process, status = terminated ? kEnded + status : status] {
        ends().emplace(process, status);
        forget(process);
    });
}

void port::output() {
    later(hand_over);
}
// No way leads out of this machine yet, and nobody keeps its secrets.
void port::outside(unsigned) {}
void port::secret(unsigned) {}

}  // extern "C++"

namespace {

// Nor does anything here outlast it.
class NoMedium final : public port::Medium {
public:
    Size size() override {
        return 0;
    }
    bool resize(Size) override {
        return false;
    }
    bool read(Size, std::span<std::byte>) override {
        return false;
    }
    bool write(Size, std::span<const std::byte>) override {
        return false;
    }
    bool flush() override {
        return false;
    }
};

}  // namespace

extern "C++" port::Medium& port::medium() {
    static NoMedium none;
    return none;
}

}  // namespace okal
