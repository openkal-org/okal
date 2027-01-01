module;
#include <okal/base.h>
#include <openarch/abi.h>
#include <openkal/random.h>
#include <openkal/stream.h>
#include <openkal/task.h>
#include <openkal/time.h>

module kernel.programs;
import std;
import kernel.entries;
import kernel.files;
import kernel.pages;
import kernel.space;
import okal;
import okal.names;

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
        std::array<std::byte, 4096> bytes;
    };
    std::vector<std::unique_ptr<State>> states;
    std::size_t depth = 0;

    void* deeper() {
        if (depth == states.size())
            states.push_back(std::make_unique<State>());
        return states[depth++]->bytes.data();
    }
};

// The memory of whoever runs next; the keeper needs none of its own.
void turn_to(base::Task& next) {
    if (next.owner)
        static_cast<Runner*>(next.owner)->space->use();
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
    spaces().erase(program);
    okal::control::forget(program);
}

[[noreturn]] void end_here() {
    Runner* const runner = here();
    const unsigned program = runner->program;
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
void report(const arch_trap_frame& why, const void* state) {
    std::array<char, 200> image;
    const std::size_t size =
        std::min(image.size(), okal::control::led_to(here()->program, image.data(), image.size()));
    std::println("okal: {} failed at {:#x}, address {:#x}, stack {:#x}, trap {}",
                 std::string_view(image.data(), size), why.pc, why.addr,
                 arch_user_get(state, ARCH_USER_STACK), why.cause);
}

int cause_of(int trap) {
    switch (trap) {
        case ARCH_TRAP_PAGE_FAULT:
        case ARCH_TRAP_UNALIGNED:
            return okal::cause::memory;
        case ARCH_TRAP_BREAKPOINT:
        case ARCH_TRAP_ILLEGAL:
            return okal::cause::illegal;
        default:
            return okal::cause::arithmetic;
    }
}

// --- calls

// What a program calls, with the eight arguments each of them is given, and the address of those
// that follow.
Word call(const okal::names::Name& name, const void* state) {
    constexpr unsigned kArguments = 8;
    std::array<Word, kArguments> arguments{};
    const auto registers = static_cast<unsigned>(arch_user_arguments());
    const Size stack =
        arch_user_get(state, ARCH_USER_STACK) + static_cast<Size>(arch_user_stack_arguments());
    for (unsigned at = 0; at < kArguments; ++at)
        if (at < registers)
            arguments[at] =
                static_cast<Word>(arch_user_get(state, ARCH_USER_ARGUMENT + static_cast<int>(at)));
    // A call that has fewer finds whatever lies there, and does not look at it.
    if (registers < kArguments)
        own().read(&arguments[registers], stack, (kArguments - registers) * sizeof(Word));
    const Size others =
        stack + (kArguments > registers ? kArguments - registers : 0) * sizeof(Word);
    const auto [a, b, c, d, e, f, g, h] = arguments;
    return name.function(a, b, c, d, e, f, g, h, static_cast<Word>(others));
}

// A page is there now that was not, or not so; with the lock, for it may be a file's.
bool mend(Size address) {
    const okal::Outside lock(here()->slot);
    return own().mend(address) || (let_go_filed() && own().mend(address));
}

// Goes on with the program until the call that began here returns.
Word run(void* state) {
    const std::span<const okal::names::Name> names = okal::names::all();
    for (;;) {
        base::before_program();
        arch_trap_frame why{};
        arch_user_run(state, &why);
        switch (why.kind) {
            case ARCH_TRAP_CALL:
                {
                    const Size number = arch_user_get(state, ARCH_USER_NUMBER);
                    if (number == entries::kReturned)
                        return static_cast<Word>(arch_user_get(state, ARCH_USER_ARGUMENT));
                    if (number >= names.size())
                        fail(okal::cause::illegal);
                    arch_user_set(state, ARCH_USER_RESULT,
                                  static_cast<Size>(call(names[number], state)));
                    break;
                }
            case ARCH_TRAP_INTERRUPT:
                base::interrupted(why);
                if (own().over)
                    okal::port::leave();
                break;
            case ARCH_TRAP_PAGE_FAULT:
                if (mend(why.addr))
                    break;
                [[fallthrough]];
            default:
                report(why, state);
                fail(cause_of(why.kind));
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

void start_task(unsigned program, unsigned slot) {
    constexpr Size kStack = Size{128} << 10;
    AddressSpace* const space = space_of(program);
    auto* const runner = new Runner{.slot = slot, .program = program, .space = space};
    base::Task* const task = base::start(begin_task, runner, kStack);
    if (!task)
        throw std::bad_alloc();
    base::let_go(*task);
    ++space->tasks;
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
            !space.write(at, some.data(), now))
            return okal::kNoMemory;
    }
    const Size table = entries::table();
    if (!space.write(flat.table, &table, sizeof table))
        return okal::kNoMemory;
    if (flat.writable != flat.base)
        space.protect(flat.base, flat.writable - flat.base, Rights::execute);
    return okal::kOk;
}

int try_begin(unsigned program) {
    auto space = std::make_unique<AddressSpace>();
    Flat flat{};
    if (const int error = place(is_image(program) ? loader() : own_file(program), *space, flat))
        return error;
    entries::show(*space);
    const unsigned slot = okal::control::begin(program, flat.base, flat.end, flat.entry, kPrograms);
    if (!slot)
        return okal::kNoMemory;
    spaces().emplace(program, std::move(space));
    start_task(program, slot);
    return okal::kOk;
}

void begin_copy(unsigned program, unsigned from) {
    auto space = std::make_unique<AddressSpace>();
    AddressSpace* const original = space_of(from);
    if (!original || !space->copy(*original))
        return okal::control::refused(program, okal::kNoMemory);
    const unsigned slot = okal::control::begin_copy(program);
    if (!slot)
        return okal::control::refused(program, okal::kNoMemory);
    spaces().emplace(program, std::move(space));
    start_task(program, slot);
}

// What programs wrote, as far as it goes to the keeper.
void say() {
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
    if (arch_user_bytes() > sizeof(Runner::State))
        throw std::length_error("a program has more registers here than there is room for");
    base::on_switch(turn_to);
    entries::begin();
}

int begin(unsigned program) {
    try {
        return try_begin(program);
    } catch (const std::bad_alloc&) {
        return okal::kNoMemory;
    }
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
    return own().read(to, from, size);
}
bool port::write(Size to, const void* from, Size size) {
    return own().write(to, from, size);
}
bool port::clear(Size to, Size size) {
    return own().clear(to, size);
}
bool port::load(Size address, std::uint32_t& value) {
    std::uint32_t* const word = own().word(address, false);
    if (word)
        value = std::atomic_ref(*word).load();
    return word != nullptr;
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

Word port::enter(Size address, Word first, Word second, Size stack) {
    Runner& runner = *here();
    void* const state = runner.deeper();
    arch_user_init(state, entries::caller(), stack, address);
    arch_user_set(state, ARCH_USER_ARGUMENT + 1, static_cast<Size>(first));
    arch_user_set(state, ARCH_USER_ARGUMENT + 2, static_cast<Size>(second));
    const Word result = run(state);
    --runner.depth;
    return result;
}

// A task's stack is as long as it was asked to be, and no call is handed on.
void port::resume(Size) {}
void port::deeper(unsigned, unsigned) {}

void port::leave() {
    control::over(here()->slot);
    end_here();
}

void port::start(unsigned slot) {
    start_task(here()->program, slot);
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
    if (std::uint32_t* const word = space ? space->word(address, true) : nullptr)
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
    later(say);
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
