// The port to a program of Linux, for tests: the program that is linked with this module is the
// kernel's program, its tasks are threads, and its memory is a range of its own addresses.
module;
#include <fcntl.h>
#include <linux/futex.h>
#include <pthread.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/random.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

module okal.native;
import okal.library;
import okal;

extern "C" char** environ;

namespace okal {

namespace {

constexpr Size kMemory = Size{8} << 30;
std::atomic<bool> g_is_short = false;
thread_local bool t_has_lacked = false;
std::atomic<Size> g_asked = 0, g_fails = 0;

// Whether what is asked now is done.
bool goes_well() {
    return ++g_asked != g_fails.load();
}

// Whether memory of a program is used as is asked: it is not where there is none at that address,
// nor where what is asked now is not done, which is then for want of a page.
bool is_reached(Size address) {
    if (!address)
        return false;
    const bool is_there = goes_well();
    t_has_lacked |= !is_there;
    return is_there;
}

Size clock_of(clockid_t which) {
    timespec now{};
    ::clock_gettime(which, &now);
    return static_cast<Size>(now.tv_sec) * 1'000'000'000 + static_cast<Size>(now.tv_nsec);
}

// Where a thread's task leaves to.
thread_local jmp_buf t_left;

// A task whose thread is gone, and not before: its stack is the program's memory.
void wait_for(pthread_t thread, unsigned slot) {
    std::thread([thread, slot] {
        ::pthread_join(thread, nullptr);
        control::over(slot);
    }).detach();
}

std::string text_of(const char* path) {
    std::ifstream file(path);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

control::Bytes bytes(std::string_view text) {
    return {text.data(), text.size()};
}

// A file of this machine, where one is named for the volume to be kept in.
class Kept final : public port::Medium {
public:
    explicit Kept(const char* path) {
        if (path)
            file_ = ::open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
    }
    bool is_there() const {
        return file_ >= 0;
    }
    Size size() override {
        struct stat told{};
        return ::fstat(file_, &told) ? 0 : static_cast<Size>(told.st_size);
    }
    bool resize(Size size) override {
        return goes_well() && ::ftruncate(file_, static_cast<off_t>(size)) == 0;
    }
    bool read(Size at, std::span<std::byte> to) override {
        return goes_well() && ::pread(file_, to.data(), to.size(), static_cast<off_t>(at)) ==
                                  static_cast<ssize_t>(to.size());
    }
    bool write(Size at, std::span<const std::byte> from) override {
        return goes_well() && ::pwrite(file_, from.data(), from.size(), static_cast<off_t>(at)) ==
                                  static_cast<ssize_t>(from.size());
    }
    bool flush() override {
        return ::fdatasync(file_) == 0;
    }
private:
    int file_ = -1;
};

Size number_of(const char* variable, Size otherwise) {
    const char* const text = ::getenv(variable);
    return text ? std::strtoull(text, nullptr, 10) : otherwise;
}

// The volume of OKAL_VOLUME; OKAL_MEMORY is what of it may be in memory.
void open_volume() {
    auto& kept = static_cast<Kept&>(port::medium());
    volume().limit(number_of("OKAL_MEMORY", volume().limit()));
    if (!kept.is_there())
        return;
    if (const int error = store().open(kept, Size{16} << 30, true)) {
        ::fprintf(stderr, "okal: the volume cannot be opened: %d\n", error);
        ::abort();
    }
    std::thread([] { store().run(); }).detach();
}

// The program is begun as whatever is linked with this is loaded, before anything of it runs.
struct Begin {
    Begin() {
        void* const memory = ::mmap(nullptr, kMemory, PROT_READ | PROT_WRITE,
                                    MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
        if (memory == MAP_FAILED)
            ::abort();
        const Size start = reinterpret_cast<Size>(memory);
        open_volume();
        const unsigned program = control::new_program();
        const std::string line = text_of("/proc/self/cmdline");
        for (std::size_t at = 0; at < line.size(); at = line.find('\0', at) + 1)
            control::argument(program, bytes(line.c_str() + at));
        for (char** variable = environ; variable && *variable; ++variable) {
            const std::string_view whole(*variable);
            const std::size_t equals = whole.find('=');
            if (equals != whole.npos)
                control::variable(program, bytes(whole.substr(0, equals)),
                                  bytes(whole.substr(equals + 1)));
        }
        control::directory(program, bytes("/work"), bytes("/work"));
        control::directory(program, bytes("/"), bytes("/"));
        control::image(program, bytes("/program"));
        for (unsigned which = 0; which < 3; ++which)
            control::stream(program, which, control::new_outlet());
        const unsigned slot = control::begin(program, start, start, 0, start + kMemory);
        Task* const task = task_of(slot);
        // The first thread has the stack it was started with.
        pthread_attr_t attributes;
        void* base = nullptr;
        std::size_t size = 0;
        ::pthread_getattr_np(::pthread_self(), &attributes);
        ::pthread_attr_getstack(&attributes, &base, &size);
        ::pthread_attr_destroy(&attributes);
        task->stack = reinterpret_cast<Size>(base);
        task->stack_size = size;
        set_running(task);
    }
};
const Begin g_begin [[gnu::init_priority(200)]];

}  // namespace

void native::be_short(bool value) {
    g_is_short = value;
}
Size native::fail(Size when) {
    g_fails = when;
    return g_asked.exchange(0);
}

extern "C++" {

bool port::read(void* to, Size from, Size size) {
    if (!is_reached(from))
        return false;
    std::memcpy(to, reinterpret_cast<const void*>(from), size);
    return true;
}
bool port::write(Size to, const void* from, Size size) {
    if (!is_reached(to))
        return false;
    std::memcpy(reinterpret_cast<void*>(to), from, size);
    return true;
}
bool port::clear(Size to, Size size) {
    if (!is_reached(to))
        return false;
    std::memset(reinterpret_cast<void*>(to), 0, size);
    return true;
}
bool port::load(Size address, std::uint32_t& value) {
    if (!is_reached(address))
        return false;
    value = std::atomic_ref(*reinterpret_cast<std::uint32_t*>(address)).load();
    return true;
}
bool port::has_lacked() {
    return std::exchange(t_has_lacked, false);
}
bool port::provide(unsigned, Size, Size) {
    return goes_well();
}
// As in a page, whose memory never shrinks.
bool port::withdraw(unsigned, Size, Size) {
    return false;
}
bool port::memory(Size&, Size&) {
    return false;
}
bool port::is_short() {
    return g_is_short || !goes_well();
}
bool port::protect(unsigned, Size, Size, Rights) {
    return false;
}
bool port::map(unsigned, Size, Size, std::shared_ptr<Paged>, Size) {
    return false;
}

Size port::monotonic() {
    return clock_of(CLOCK_MONOTONIC);
}
Size port::wall() {
    return clock_of(CLOCK_REALTIME);
}
Size port::granularity() {
    return 1;
}
void port::random(void* to, Size size) {
    if (::getrandom(to, size, 0) != static_cast<ssize_t>(size))
        ::abort();
}
unsigned port::parallelism() {
    return std::thread::hardware_concurrency();
}
unsigned port::cores() {
    return 0;
}

void port::wait(std::uint32_t& word, std::uint32_t expected, Size nanoseconds) {
    constexpr Size kSecond = 1'000'000'000;
    timespec limit{};
    const bool bounded = nanoseconds < Size{1} << 62;
    if (bounded) {
        limit.tv_sec = static_cast<time_t>(nanoseconds / kSecond);
        limit.tv_nsec = static_cast<long>(nanoseconds % kSecond);
    }
    ::syscall(SYS_futex, &word, FUTEX_WAIT_PRIVATE, expected, bounded ? &limit : nullptr, nullptr,
              0);
}
void port::hasten(unsigned) {}
unsigned port::claims() {
    return 1;
}
void port::claim(unsigned) {}
void port::relax() {}
void port::wake(std::uint32_t& word, unsigned count) {
    ::syscall(SYS_futex, &word, FUTEX_WAKE_PRIVATE,
              static_cast<int>(std::min<unsigned>(count, std::numeric_limits<int>::max())), nullptr,
              nullptr, 0);
}

Word port::enter(Size address, Word first, Word second, Size) {
    return reinterpret_cast<Word (*)(Word, Word)>(address)(first, second);
}

Size port::beneath(Size arguments) {
    return arguments;
}

// A machine's program has the stacks it asks for.
void port::resume(Size) {}
void port::deeper(unsigned, unsigned) {}

void port::leave() {
    ::longjmp(t_left, 1);
}

bool port::start(unsigned slot) {
    if (!goes_well())
        return false;
    const Task& task = *task_of(slot);
    pthread_attr_t attributes;
    ::pthread_attr_init(&attributes);
    ::pthread_attr_setstack(&attributes, reinterpret_cast<void*>(task.stack), task.stack_size);
    pthread_t thread{};
    const auto body = [](void* given) -> void* {
        if (::setjmp(t_left) == 0)
            control::run(static_cast<unsigned>(reinterpret_cast<Size>(given)));
        return nullptr;
    };
    const bool is_made =
        ::pthread_create(&thread, &attributes, body, reinterpret_cast<void*>(Size{slot})) == 0;
    ::pthread_attr_destroy(&attributes);
    if (is_made)
        wait_for(thread, slot);
    return is_made;
}

void port::output() {
    std::array<std::byte, 65536> some;
    unsigned outlet = 0;
    while (const std::size_t size = next_output(some, outlet))
        for (std::size_t done = 0; done < size;) {
            const ssize_t now = ::write(outlet == 3 ? 2 : 1, some.data() + done, size - done);
            if (now <= 0)
                return;
            done += static_cast<std::size_t>(now);
        }
}

// There is one program here, and none can be started beside it.
void port::spawn(unsigned process) {
    std::thread([process] { control::refused(process, kNotSupported); }).detach();
}
void port::copy(unsigned process) {
    std::thread([process] { control::refused(process, kNotSupported); }).detach();
}
void port::outside(unsigned) {}
void port::secret(unsigned) {}
void port::request(unsigned process) {
    std::thread([process] { control::requested(process); }).detach();
}
void port::count(unsigned, Size address) {
    std::atomic_ref(*reinterpret_cast<std::uint32_t*>(address)).fetch_add(1);
}
void port::ended(unsigned, int status, int terminated) {
    constexpr int kEnded = 128;
    const int code = terminated ? kEnded + status : status;
    if (!store().is_there())
        ::_exit(code);
    // The lock is held here, and what is left is written by who needs it.
    store().finish();
    std::thread([code] {
        while (store().is_running())
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        ::_exit(code);
    }).detach();
}

port::Medium& port::medium() {
    static Kept* const kept = new Kept(::getenv("OKAL_VOLUME"));
    return *kept;
}
}

}  // namespace okal
