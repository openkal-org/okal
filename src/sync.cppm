// One lock for all that programs share, and waiting without holding it.
//
// The lock names who holds it. A task may be taken away at any moment by the worker it runs in
// being ended; that is done only after the task was marked (`retire'), so a marked holder has
// changed nothing and the lock is taken from it.
export module okal:sync;
import okal.library;
import :port;
import :types;

export namespace okal {

// How many tasks there are at once, in all programs.
inline constexpr unsigned kTasks = 1024;

class Lock {
public:
    // `who' is a task's slot, from 1.
    void acquire(unsigned who) {
        acquire(who, {});
    }
    // The same, and does what is given each time it finds the lock held.
    void acquire(unsigned who, const std::function<void()>& meanwhile);
    void nudge() {
        port::wake(word_, std::numeric_limits<unsigned>::max());
    }
    void release(unsigned who);
    bool is_awaited() {
        return std::atomic_ref(word_).load() & kAwaited;
    }
    // Whether this worker has it.
    static bool is_mine();
    // Whoever has this slot takes nothing any more, and what it holds is let go.
    void retire(unsigned who) {
        retired_[who].store(true);
    }
    void admit(unsigned who) {
        retired_[who].store(false);
    }
private:
    static constexpr std::uint32_t kAwaited = 1u << 31;
    std::uint32_t word_ = 0;  // nobody, or a slot; and whether somebody waits
    std::array<std::atomic<bool>, kTasks + 1> retired_{};
};

}  // namespace okal
