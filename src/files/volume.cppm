// The files the programs share: directories, files and links in memory, and the bytes of files as
// far as they are there. What outlasts the machine is the store's (store.cppm), which is told of
// every change.
export module okal:volume;
import okal.library;
import :object;
import :process;
import :types;

export namespace okal {

class Directory;

struct Node : Object {
    explicit Node(int kind);
    const int kind;
    Size identity;
    Size modified = 0;
    Size changed = 0;
    bool writable = true;
    bool executable = false;
    // What it is called where it is, for a name that is asked for from the root.
    Directory* parent = nullptr;
    std::string name;
    // How many names it has. One without any is there for those that have it open.
    unsigned names = 0;

    // The store has to be told of it, and has been told that it exists.
    bool is_touched = false;
    bool is_recorded = false;

    // Its contents changed, or what is recorded of it did.
    void was_modified();
    void was_changed();
};

class Contents;

// Bytes of one part of a file. Whoever writes them out holds them as well, and they are copied then
// before they are changed.
struct Block : Object {
    static Ref<Block> of(Size room);
    ~Block() override;
    std::unique_ptr<std::byte[]> bytes;
    Size room = 0;

    // Where it is a copy of what the store has: whose, and its place among those, the one that was
    // not asked for longest first.
    Contents* owner = nullptr;
    Size index = 0;
    Block* before = nullptr;
    Block* after = nullptr;
};

// The bytes of a file, in parts. A part is in memory, in the store or in both; what lies behind the
// bytes it has reads as zero and takes no room.
class Contents {
public:
    static constexpr Size kPart = 65536;
    // A file longer than memory could ever hold is refused; one with parts nothing is in is not.
    static constexpr Size kLongest = Size{1} << 40;

    struct Part {
        Ref<Block> block;
        std::uint32_t size = 0;
        // Where the store has exactly these bytes, in its units; zero where it does not.
        std::uint32_t place = 0;
        // The store has to be told of it.
        bool is_noted = false;
    };

    explicit Contents(Node& of) : node_(of) {}
    ~Contents();
    Contents(const Contents&) = delete;
    Contents& operator=(const Contents&) = delete;

    Size size() const {
        return size_;
    }
    // Bytes to the program, or to this module: `kOk', `kInvalid' where the program's memory does
    // not take them, or `kIo'.
    int give(Size offset, Size size, Size to);
    int read(Size offset, std::span<std::byte> to);
    // From the program, or from this module: `kOk', `kInvalid' or `kNoSpace'.
    int take(Size offset, Size size, Size from);
    int write(Size offset, std::span<const std::byte> from);
    int resize(Size size);

    // For the store: the parts, those it has to be told of, and what it found where it began.
    std::vector<Part>& parts() {
        return parts_;
    }
    std::vector<std::uint32_t>& noted() {
        return noted_;
    }
    void restore(Size size);
    void note(Size index);
private:
    int put(Size offset, Size size, auto&& fill);
    int change(Size index, Size within, Size size, auto&& fill);
    const std::byte* bytes(Size index);
    void let_go(Part& part);
    Node& node_;
    std::vector<Part> parts_;
    std::vector<std::uint32_t> noted_;
    Size longest_ = 0;  // how many parts the store may know of
    Size size_ = 0;
};

class OpenFile;

struct File : Node {
    File() : Node(kind::file), contents(*this) {}
    Contents contents;

    struct Locked {
        const OpenFile* holder;
        Size begin;
        Size end;
        bool exclusive;
    };
    std::vector<Locked> locks;
    Queue unlocked;

    // The whole of it in a program's memory, for the shared regions that program has of it.
    struct Shared {
        unsigned process;
        Size address;
        Size room;
        unsigned regions;
        bool written;
    };
    std::vector<Shared> shared;
};

struct Link : Node {
    explicit Link(std::string to) : Node(kind::link), target(std::move(to)) {}
    std::string target;
};

class Directory : public Node {
public:
    Directory() : Node(kind::directory) {}
    ~Directory() override;
    Node* find(std::string_view called) const;
    void add(std::string_view called, Ref<Node> node);
    Ref<Node> remove(std::string_view called);
    bool empty() const {
        return names_.empty();
    }
    // The first name after this one, in the order names have; null after the last.
    const std::pair<const std::string, Ref<Node>>* after(std::string_view called) const;
    const std::pair<const std::string, Ref<Node>>* first() const;
    const std::map<std::string, Ref<Node>, std::less<>>& all() const {
        return names_;
    }
    // A name the store has, or none any more.
    void restore(std::string_view called, Ref<Node> node);
    // Woken as a name in it changed, or a file of it was written; and how often that was.
    Queue changes;
    Size changes_seen = 0;
    void tell() {
        ++changes_seen;
        changes.wake_all();
    }
private:
    std::map<std::string, Ref<Node>, std::less<>> names_;
};

// A name programs listen at. The listener is not held by it: the name stays when that one is gone.
struct Meeting : Node {
    Meeting() : Node(kind::other) {}
    class Listener* listener = nullptr;
};

class Volume {
public:
    static constexpr Size kNameLimit = 4096;
    static constexpr Size kComponentLimit = 255;
    static constexpr int kLinksFollowed = 40;

    Volume();
    Directory& root() {
        return *root_;
    }
    // Files that are being put there, by whatever names: kept as others are, and nowhere to be
    // found. Of a volume that is opened again they are no part.
    Directory& unfinished() {
        return *unfinished_;
    }

    // How many bytes of files may be in memory, and how many are.
    void limit(Size bytes) {
        limit_ = bytes;
    }
    Size limit() const {
        return limit_;
    }
    Size used() const {
        return used_;
    }
    bool use(Size bytes);
    void hold(Size bytes) {
        used_ += bytes;
    }
    // Lets copies of what the store has go, until so many bytes more are not more than that.
    bool make_room(Size bytes, Size most);
    void let_go(Size bytes) {
        used_ -= bytes;
    }
    // A block that can be let go, because the store has its bytes; and one that no longer can, or
    // is asked for again.
    void keep(Block& block, Contents& owner, Size index);
    void forget(Block& block);

    // Nothing but the root, as before anything was put there.
    void clear();

    struct Found {
        int error = kOk;
        Ref<Directory> directory;  // where the name is, or would be
        std::string name;          // empty where the place is a directory that was not named
        Ref<Node> node;            // null where nothing has the name
        Size rights = 0;           // what may not be done there, for who asked
    };
    struct Way {
        bool follow_last = true;
        bool no_links = false;  // no part of the name is followed through a link
        const Covers* covers = nullptr;
    };
    // What a name of a program refers to: relative, and never ascending.
    Found find(Directory& from, std::string_view name, Way way);
    // What a name of the keeper's or of a link refers to: from the root where it begins with a
    // separator.
    Found walk(Directory& from, std::string_view name, Way way);

    std::string path(const Node& node) const;
    // The directories of a name and the file at its end, as the keeper puts them there.
    Ref<Directory> make_directories(std::string_view path);
private:
    Ref<Directory> root_;
    Ref<Directory> unfinished_;
    Size limit_ = Size{512} << 20;
    Size used_ = 0;
    Block* oldest_ = nullptr;
    Block* newest_ = nullptr;
};

Volume& volume();

// Who has the lock and can let it go to wait: a task in its program, or the keeper's worker.
struct Holding {
    Holding(Guard& of) : guard(&of) {}
    Holding(Outside& of) : keeper(&of) {}
    Guard* guard = nullptr;
    Outside* keeper = nullptr;
};

// What a volume is kept in, as far as the volume and the files know of it. This one keeps nothing;
// a kernel that has no medium has nothing else. All of it is asked with the lock held.
class Keeping {
public:
    virtual bool is_there() const {
        return false;
    }
    // A node changed; a name of a directory did.
    virtual void touch(Node&) {}
    virtual void name(Directory&, std::string_view) {}
    // Of so many bytes that are kept at a place for a file, those behind the first `size' are its
    // no longer.
    virtual void release(const Node&, std::uint32_t, Size, Size = 0) {}
    // Reads while the caller holds the lock, for those that cannot let it go.
    virtual bool load(std::uint32_t, std::span<std::byte>) {
        return false;
    }
    // The parts of a range that are to be read are in memory after this, or those of which a write
    // leaves something; what could not be had is read when it is used, with the lock held. `waited'
    // is set where the lock was let go in between: what was known before may be otherwise.
    virtual int fetch(Holding, File&, Size, Size, bool, bool&) {
        return kOk;
    }
    // Memory for so many bytes that are to be written.
    virtual int make_room(Holding, Size, bool&) {
        return kOk;
    }
    // Everything that was done before is written.
    virtual int settle(Holding) {
        return kOk;
    }
    // How much there may be, and how much there is.
    virtual Size most() const {
        return 0;
    }
    virtual Size taken() const {
        return 0;
    }

    // The volume as it was, by names.
    struct Snapshot {
        std::string name;
        Size taken = 0;  // nanoseconds since 1970
        Size at = 0;     // the batch that says all of it
    };
    // Both are asked for, and done by the next writing. Refused at once: a name that is no name,
    // one that is there, and the removal of one that is not.
    virtual int take_snapshot(std::string_view) {
        return kNotSupported;
    }
    virtual int remove_snapshot(std::string_view) {
        return kNotFound;
    }
    virtual std::span<const Snapshot> snapshots() const {
        return {};
    }
protected:
    ~Keeping() = default;
};

Keeping& keeping();
// From now on, by this; by nothing where it is null.
void keep_by(Keeping* by);

// Nodes are numbered from here on.
void identities_from(Size next);

}  // namespace okal
