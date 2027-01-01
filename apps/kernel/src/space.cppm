// A program's memory: which addresses it may use and how, and the pages that lie there. A page is
// there once it was first touched.
export module kernel.space;
import okal.library;
import kernel.pages;
import okal;

export namespace kernel {

using okal::port::Paged;
using okal::port::Rights;

class AddressSpace {
public:
    // Where the addresses of programs end, and the kernel's begin behind.
    static constexpr okal::Size kLimit = okal::Size{1} << 47;

    // Null where there is no memory for its first table.
    static std::unique_ptr<AddressSpace> make();
    ~AddressSpace();
    AddressSpace(const AddressSpace&) = delete;
    AddressSpace& operator=(const AddressSpace&) = delete;

    // What is in none of them is reached by the kernel alone: where its own space is.
    void use();
    static void use_none();

    // These addresses may be used from here on. What was provided before stays as it is, and the
    // rest reads as zero. They are of whole pages, as all ranges here are.
    void provide(okal::Size begin, okal::Size size, Rights rights = Rights::write);
    // What is provided there holds those bytes, from `at' on, as it is first touched.
    void map(okal::Size begin, okal::Size size, std::shared_ptr<Paged> from, okal::Size at);
    // They may not be used any more, and what lay there is gone.
    void withdraw(okal::Size begin, okal::Size size);
    // The same rights for what is there; false where a part of it is not.
    bool protect(okal::Size begin, okal::Size size, Rights rights);
    // A page of the kernel's that every program reads and may run.
    void show(okal::Size address, std::byte* page);

    // Whether memory of it could be used, or why it could not: it is not the program's to use so,
    // or it is, and there is no page for it.
    enum class Reached { yes, not_allowed, no_memory };
    // What failed at this address may go on: a page is there now, as it is to be used.
    Reached mend(okal::Size address);

    // Bytes of it, as the program itself could move them. Where it is not `yes', some of them may
    // have been moved.
    Reached read(void* to, okal::Size from, okal::Size size);
    Reached write(okal::Size to, const void* from, okal::Size size);
    Reached clear(okal::Size to, okal::Size size);
    // The word at an address, which is a multiple of its size.
    Reached word(std::uint32_t*& found, okal::Size address, bool writes);

    // The same memory as another's. What one of them writes the other does not see: the pages are
    // both's until then. False where there is no memory for the tables.
    bool copy(AddressSpace& other);

    // Its tasks, and whether its program is over: with the last of them it can be given up.
    unsigned tasks = 0;
    bool over = false;
private:
    struct Area {
        okal::Size end;
        Rights rights;
        std::shared_ptr<Paged> from;  // what it holds where nothing was written, or nothing
        okal::Size at = 0;            // of it, where this begins
    };
    using Table = std::uint64_t;

    explicit AddressSpace(Table* root);
    Table* entry(okal::Size address, bool makes);
    void divide(okal::Size at);
    const std::pair<const okal::Size, Area>* area(okal::Size address) const;
    Reached page(std::byte*& found, okal::Size address, bool writes);
    void set(okal::Size address, Table& entry, std::byte* page, Rights rights);
    void each(Table* table, int level, okal::Size begin,
              const std::function<void(okal::Size, Table&)>& with);
    void drop(Table* table, int level);
    bool is_used() const;

    std::map<okal::Size, Area> areas_;  // by where each begins
    Table* root_;
    okal::Size pages_ = 0;
};

}  // namespace kernel
