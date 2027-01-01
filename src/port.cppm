// What the kernel asks of where it runs: a web page, a machine of its own, or a program that tests
// it. It is declared here and defined by exactly one package that is linked with it.
//
// A program lies in memory of its own, which the kernel does not see: every byte that goes to it
// or comes from it passes here. None of these is called with a pointer a program gave without its
// length.
export module okal:port;
import okal.library;
import :types;

// Of no module, so that another one defines them.
export extern "C++" {
    namespace okal::port {

    // --- the memory of the calling program

    // Bytes of it. False where they do not lie in it; nothing is then moved.
    bool read(void* to, Size from, Size size);
    bool write(Size to, const void* from, Size size);
    bool clear(Size to, Size size);
    // The word at an address of it, read as other tasks write it.
    bool load(Size address, std::uint32_t& value);
    // Whether one of these was false, since this was last asked, for want of memory: what it was
    // to use is the program's, and there is none to be had for it.
    bool has_lacked();

    // A program's memory may be used here from now on, by it and by the kernel for it. False where
    // there is no more. What was provided already stays as it is.
    bool provide(unsigned process, Size begin, Size size);
    // It is not used here any more. True where nothing of it is left: it reads as zero as it is
    // provided again.
    bool withdraw(unsigned process, Size begin, Size size);
    // What a program may do with memory that was provided. False where this place does not know of
    // it: a program then does what it likes with all it has, and can run nothing it wrote. Asked
    // about nothing, it says only that.
    enum class Rights { read, write, execute };
    bool protect(unsigned process, Size begin, Size size, Rights rights);

    // A file's bytes, as they are at the moment they are read.
    class Paged {
    public:
        virtual ~Paged() = default;
        // The same for all that have the same bytes, and for none that has others.
        virtual std::array<Size, 3> identity() const = 0;
        // Zeros behind the last of them.
        virtual void read(Size at, std::span<std::byte> to) = 0;
    };
    // Memory that was provided holds those bytes, from `at' on; they are read, with the lock held,
    // as a program first touches them, and what it writes is its own. All is in whole pages. False
    // where this place cannot: the kernel then copies them.
    bool map(unsigned process, Size begin, Size size, std::shared_ptr<Paged> from, Size at);

    // How much memory there is for all programs, and how much of it is free. False where each
    // program has its own, and what is free of that is known here.
    bool memory(Size& all, Size& free);

    // Whether the kernel itself has little memory left. Nothing is then made for a program, which
    // is told so; what is under way goes on, and has enough for its end. `operator new' gives the
    // kernel what was kept for that, and that with `std::nothrow' does not.
    bool is_short();

    // --- time, and what nobody foresees

    // Nanoseconds: of a clock that only goes forward, and since 1970.
    Size monotonic();
    Size wall();
    Size granularity();
    void random(void* to, Size size);

    // --- tasks

    // How many can run at one moment, and on how many cores; zero where that is not known.
    unsigned parallelism();
    unsigned cores();
    // Waits while the kernel's word holds what is expected, for so many nanoseconds or without end.
    void wait(std::uint32_t& word, std::uint32_t expected, Size nanoseconds);
    void wake(std::uint32_t& word, unsigned count);
    // The calling task waits for the kernel's lock, which whoever has this slot holds: it is to go
    // on no later than this one would.
    void hasten(unsigned slot);
    // The lock was given back, and those that waited for it go first where they would have.
    void relax();

    // How many claims on the processor a task can choose from: the first is the usual one, and each
    // further one is less. One where all tasks have the same.
    unsigned claims();
    void claim(unsigned which);

    // Calls the program's function at an address; what it returns. Not to be called with the lock
    // held.
    Word enter(Size address, Word first, Word second, Size stack);
    // From where a caller's stack is free downwards, whose further arguments lie at an address: a
    // processor may keep there where the call returns to.
    Size beneath(Size arguments);
    // Calls what lies at an address of the program as okbc put it there, a call that another worker
    // of the task had no more stack for; and has another worker do that (`control::carry_on').
    void resume(Size call);
    void deeper(unsigned slot, unsigned level);
    // Leaves the program's code and the kernel's: the calling task has nothing more to run.
    [[noreturn]] void leave();
    // A task was made: something is to run it (`run_task'). False where there is no memory for
    // that.
    bool start(unsigned slot);

    // --- programs; what is asked here is answered by `control', now or later

    // A program is to be begun: its file is to be read, and it is begun or refused.
    void spawn(unsigned process);
    // A program is to be begun in a copy of the calling one's memory: it is copied, and the program
    // begun there (`control::begin_copy') or refused.
    void copy(unsigned process);
    // Somebody asked a program to end that reads a word of its own for it (`control::requested').
    void request(unsigned process);
    // Adds one to a word of a program that is not the calling one.
    void count(unsigned process, Size address);
    // The program ended: by itself, or by what (`kByItself').
    void ended(unsigned process, int status, int terminated);

    // --- what lies outside

    // Something was written to an outlet, and nothing had been left before it (`next_output'). Said
    // with the lock held.
    void output();
    // A way out has something to be done (`control::outside_…').
    void outside(unsigned passage);
    // Something is asked of whoever keeps secrets (`control::secret_asked').
    void secret(unsigned number);

    // Bytes that outlast the kernel. One worker reads and writes them.
    class Medium {
    public:
        virtual ~Medium() = default;
        virtual Size size() = 0;
        // False where there is no room for a longer one.
        virtual bool resize(Size size) = 0;
        virtual bool read(Size at, std::span<std::byte> to) = 0;
        virtual bool write(Size at, std::span<const std::byte> from) = 0;
        // What was written before outlasts whatever happens after.
        virtual bool flush() = 0;
    };
    // The one there is where this runs.
    Medium& medium();

    }  // namespace okal::port
}
