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
                if (own().mend(why.addr))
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

// The file, where it is to lie; the error where it cannot be.
int place(unsigned program, AddressSpace& space, Flat& flat) {
    using okal::control::read_program_file;
    const Size size = okal::control::program_file_size(program);
    if (read_program_file(program, 0, &flat, sizeof flat) != sizeof flat ||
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
        if (read_program_file(program, at - flat.base, some.data(), now) !=
                static_cast<Word>(now) ||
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
    if (const int error = place(program, *space, flat))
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

void prepare() {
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
    if (!space || size > kPrograms || begin > kPrograms - size || size > Pages::free())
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
