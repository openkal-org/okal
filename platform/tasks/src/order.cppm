// In which order tasks run on a processor, and what they wait for.
//
// Every task has a time it is due at, and whoever is due first runs first. That time is given with
// each turn, and is a while later the less the task claims. So a task that waited goes before those
// that used their turns meanwhile, one that claims little has its turn all the same, and nobody is
// ready without end. (The earliest virtual deadline first: C. Kolivas, BFS, 2009.)
// An urgent task is always due: it runs as long as it does not wait.
export module okal.tasks:order;
import openkal.types;

export namespace okal::tasks {

// Nanoseconds of a clock that only goes forward.
using Time = kal_u64;
inline constexpr Time kNever = ~Time{0};

enum class Claim : unsigned char { usual, low, background, urgent };

// So long a task runs where others could.
inline constexpr Time kTurn = 4'000'000;
// And so much later it is due, by what it claims.
constexpr Time lateness(Claim claim) {
    switch (claim) {
        case Claim::urgent:
            return 0;
        case Claim::usual:
            return kTurn;
        case Claim::low:
            return 50'000'000;
        case Claim::background:
            return 1'000'000'000;
    }
    return 0;
}

// What the order has of a task, all zero before it begins. It makes none and takes none away.
struct Entry {
    struct Links {
        Entry* next = nullptr;
        Entry* previous = nullptr;
    };
    Links line;     // among those that are ready, or that wait at words
    Links waiting;  // among those that wait for a time
    Time due = 0;
    Time own_due = 0;  // when it would be, where it was hastened, or never
    Time left = 0;     // of its turn
    Time until = 0;    // it waits for no longer than this
    Time since = 0;    // it waits
    const kal_u32* word = nullptr;
    Claim claim = Claim::usual;
    bool is_ready = false;
    bool is_late = false;  // nobody woke it before its time
};

// Entries by a time each has, the earliest first; of two with the same one, whoever came first.
template <Entry::Links Entry::* kLinks, Time Entry::* kTime>
class Line {
public:
    Entry* first() const {
        return first_;
    }
    static Entry* after(const Entry& entry) {
        return (entry.*kLinks).next;
    }
    void add(Entry& entry) {
        Entry* before = last_;
        while (before && before->*kTime > entry.*kTime)
            before = (before->*kLinks).previous;
        Entry*& next = before ? (before->*kLinks).next : first_;
        entry.*kLinks = {next, before};
        (next ? (next->*kLinks).previous : last_) = &entry;
        next = &entry;
    }
    void remove(Entry& entry) {
        const auto [next, previous] = entry.*kLinks;
        (previous ? (previous->*kLinks).next : first_) = next;
        (next ? (next->*kLinks).previous : last_) = previous;
    }
private:
    Entry* first_ = nullptr;
    Entry* last_ = nullptr;
};

// Words are looked for in so many lines, by their addresses.
template <unsigned kLines>
class Order {
public:
    // It is a task from now on.
    void begin(Entry& entry, Time now) {
        entry.until = entry.own_due = kNever;
        begin_turn(entry, now);
    }
    // It may run from now on.
    void add(Entry& entry) {
        entry.is_ready = true;
        ready_.add(entry);
    }
    // Who runs next, and is no longer among those that are ready; or null.
    Entry* take() {
        Entry* const entry = ready_.first();
        if (entry) {
            ready_.remove(*entry);
            entry->is_ready = false;
        }
        return entry;
    }
    bool is_empty() const {
        return !ready_.first();
    }
    // Whether somebody is due before one that runs.
    bool is_due_before(const Entry& running) const {
        return ready_.first() && ready_.first()->due < running.due;
    }

    // Whether one is ready that no other may keep waiting.
    bool is_urgent() const {
        return ready_.first() && ready_.first()->claim == Claim::urgent;
    }

    // It ran for so long. True where its turn is over, and it has the next one.
    bool spend(Entry& entry, Time ran, Time now) {
        if (entry.claim == Claim::urgent)
            return false;
        if (ran < entry.left) {
            entry.left -= ran;
            return false;
        }
        begin_turn(entry, now);
        return true;
    }
    void begin_turn(Entry& entry, Time now) {
        entry.left = kTurn;
        const Time due = entry.claim == Claim::urgent ? 0 : now + lateness(entry.claim);
        (entry.own_due == kNever ? entry.due : entry.own_due) = due;
    }

    // It is due no later than that, until it is relaxed: then when it is by itself.
    void hasten(Entry& entry, Time due) {
        if (entry.due <= due)
            return;
        if (entry.own_due == kNever)
            entry.own_due = entry.due;
        if (entry.is_ready)
            ready_.remove(entry);
        entry.due = due;
        if (entry.is_ready)
            ready_.add(entry);
    }
    // One that runs.
    void relax(Entry& entry) {
        if (entry.own_due != kNever)
            entry.due = entry.own_due;
        entry.own_due = kNever;
    }

    // It waits at a word, or at none, until that time at the latest.
    void wait(Entry& entry, const kal_u32* word, Time until, Time now) {
        entry.word = word;
        entry.since = now;
        entry.until = until;
        entry.is_late = false;
        if (word)
            line_of(word).add(entry);
        if (until != kNever)
            timed_.add(entry);
    }
    // So many of those that wait at a word may go on, whoever waits longest first.
    unsigned wake(const kal_u32* word, kal_uintptr count, Time now) {
        unsigned woken = 0;
        for (Entry* entry = line_of(word).first(); entry && woken < count;) {
            Entry* const next = WordLine::after(*entry);
            if (entry->word == word)
                go_on(*entry, now), ++woken;
            entry = next;
        }
        return woken;
    }
    // And all whose time has come.
    void wake_late(Time now) {
        while (Entry* const entry = timed_.first()) {
            if (entry->until > now)
                return;
            entry->is_late = true;
            go_on(*entry, now);
        }
    }
    // When the first of them is to go on.
    Time next_time() const {
        return timed_.first() ? timed_.first()->until : kNever;
    }
private:
    using WordLine = Line<&Entry::line, &Entry::since>;

    void go_on(Entry& entry, Time now) {
        if (entry.word)
            line_of(entry.word).remove(entry);
        if (entry.until != kNever)
            timed_.remove(entry);
        entry.word = nullptr;
        entry.until = kNever;
        // What a usual one waited is given back to its turn: one that waits for half of the time or
        // more keeps the time it was due at, and goes before those that compute. Of one that claims
        // less others are not kept waiting for it, however much it waits itself.
        const Time waited = now - entry.since;
        if (entry.claim == Claim::usual)
            entry.left = waited < kTurn - entry.left ? entry.left + waited : kTurn;
        else if (entry.claim != Claim::urgent)
            entry.due = now + lateness(entry.claim);
        add(entry);
    }
    WordLine& line_of(const kal_u32* word) {
        if constexpr (kLines == 1)
            return words_[0];
        else
            return words_[reinterpret_cast<kal_uintptr>(word) / sizeof *word * 2654435769u %
                              (kal_uintptr{1} << 32) * kLines >>
                          32];
    }

    Line<&Entry::line, &Entry::due> ready_;
    Line<&Entry::waiting, &Entry::until> timed_;
    WordLine words_[kLines];
};

}  // namespace okal::tasks
