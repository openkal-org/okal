// Programs as this machine runs them: each in a memory of its own, its tasks on the processor by
// turns; and the keeper, who does what the kernel asks to be done later.
export module kernel.programs;
import okal.library;
import okal;

export namespace kernel::programs {

// A file that is put into a program's memory as it is, for the loader of all others, and for a
// program that needs none. It begins with this, in the order of a little-endian machine.
struct Flat {
    static constexpr std::array<char, 8> kMagic{'o', 'k', 'a', 'l', 'f', 'l', 'a', 't'};
    std::array<char, 8> magic;
    okal::Size base;      // where its first byte lies
    okal::Size writable;  // from here on it is written to; before, it is run and read
    okal::Size filed;     // where the file ends
    okal::Size end;       // and the program, whose rest reads as zero
    okal::Size entry;
    okal::Size table;  // where the kernel writes the address of `entries::table'
};

// Once, before the first program; with the loader of images, as it is, where there is one.
void prepare(std::span<const std::byte> loader);
// What is done for the kernel where no lock is held, in the order it was asked for.
void later(std::function<void()> what);
// Begins a program that was prepared; whether it could be.
int begin(unsigned program);
// Does what there is to do until this program ended, and what it wrote was said: its status.
int keep(unsigned program);

}  // namespace kernel::programs
