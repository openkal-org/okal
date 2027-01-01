// The machine's memory for programs, by pages. One may belong to several address spaces: to a
// program and the copy of it, until one of them writes there.
export module kernel.pages;
import okal.library;
import okal;

export namespace kernel {

inline constexpr okal::Size kPage = 4096;

class Pages {
public:
    // One that reads as zero, and belongs to whoever asked; null where there is no more.
    static std::byte* take();
    static void share(const std::byte* page);
    static bool is_shared(const std::byte* page);
    // One less has it; the last one's goes back.
    static void let_go(std::byte* page);

    // How much memory there is, and how much of it is free.
    static okal::Size all();
    static okal::Size free();
};

}  // namespace kernel
