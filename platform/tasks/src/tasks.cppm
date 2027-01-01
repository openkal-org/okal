// Tasks on one processor, for a kernel of any size. What the processor does, and its clock, are of
// whoever uses this (`Machine'):
//
//   static Time now();
//   static void interrupt_at(Time);          // at that time at the latest, or never
//   static void rest();                      // until an interrupt was taken
//   static void turn_to(Task& from, Task&);  // `from' goes on here as somebody turns to it
//   struct Quiet;                            // no interrupt is taken as long as one lives
export module okal.tasks;
import openkal.types;
export import :order;

export namespace okal::tasks {

template <class Machine, class Task, unsigned kLines = 1>
class Scheduler {
public:
    // What calls is a task from now on, and the one that runs.
    explicit constexpr Scheduler(Task& first) : running_(&first) {}

    Task& running() const {
        return *running_;
    }

    // It runs from now on, where nobody is due before it.
    void start(Task& task) {
        const Quiet quiet;
        order_.begin_turn(task, Machine::now());
        order_.add(task);
    }

    // Waits at a word as long as it holds what is expected, and until that time at the latest.
    // False where nobody woke it. At no word it waits for the time.
    bool wait(const kal_u32* word, kal_u32 expected, Time until) {
        const Quiet quiet;
        if (word && *const_cast<const volatile kal_u32*>(word) != expected)
            return true;
        Task& task = *running_;
        const Time now = Machine::now();
        account(now);
        order_.wait(task, word, until, now);
        others();
        return !task.is_late;
    }
    // Those go on. Whoever is due before the running one runs as soon as that gives way, and an
    // urgent one before it goes on.
    unsigned wake(const kal_u32* word, kal_uintptr count) {
        const Quiet quiet;
        const unsigned woken = order_.wake(word, count, Machine::now());
        has_woken_ |= woken != 0;
        return woken;
    }
    // Whether it woke somebody since others could run last, who may be due before it.
    bool has_woken() const {
        return has_woken_;
    }

    // The rest of its turn is for others, where there are any.
    void yield() {
        const Quiet quiet;
        order_.begin_turn(*running_, Machine::now());
        order_.add(*running_);
        others();
    }
    // Whoever is due before it runs first.
    void give_way() {
        const Quiet quiet;
        const Time now = Machine::now();
        has_woken_ = false;
        order_.wake_late(now);
        account(now);
        if (order_.is_due_before(*running_)) {
            order_.add(*running_);
            others();
        }
        arm(now);
    }
    // The running one waits for what this one has: it is due no later than that.
    void hasten(Task& task) {
        const Quiet quiet;
        order_.hasten(task, running_->due);
    }
    // The running one has given back what others waited for.
    void relax() {
        {
            const Quiet quiet;
            order_.relax(*running_);
        }
        give_way();
    }
    // It does not run again. Where it is over its stack is still in use until somebody else runs.
    void stop() {
        const Quiet quiet;
        others();
    }

    void claim(Claim what) {
        const Quiet quiet;
        running_->claim = what;
        order_.begin_turn(*running_, Machine::now());
    }

    // Before the running one goes on with what may be interrupted. An urgent one that it woke runs
    // first. An interrupt is to come as its turn ends, where somebody waits for that, and as the
    // first of those that wait for a time is to go on.
    void go_on() {
        const Quiet quiet;
        if (order_.is_urgent() && running_->claim != Claim::urgent) {
            account(Machine::now());
            order_.add(*running_);
            others();
        }
        arm(Machine::now());
    }
private:
    using Quiet = Machine::Quiet;

    void account(Time now) {
        order_.spend(*running_, now - began_, now);
        began_ = now;
    }
    void arm(Time now) {
        const bool has_end = running_->claim != Claim::urgent && !order_.is_empty();
        const Time ends = has_end ? now + running_->left : kNever, wakes = order_.next_time();
        const Time until = ends < wakes ? ends : wakes;
        // One that comes too early costs little, and to tell the processor costs more than a call
        // does.
        if (interrupt_ <= now || interrupt_ > until)
            Machine::interrupt_at(interrupt_ = until);
    }
    // The running one is in the order, or waits, or is over.
    void others() {
        has_woken_ = false;
        Entry* next = nullptr;
        for (;;) {
            order_.wake_late(Machine::now());
            if ((next = order_.take()))
                break;
            Machine::interrupt_at(interrupt_ = order_.next_time());
            Machine::rest();
        }
        began_ = Machine::now();
        if (next == running_)
            return;
        Task& from = *running_;
        running_ = static_cast<Task*>(next);
        Machine::turn_to(from, *running_);
    }

    Order<kLines> order_;
    Task* running_;
    Time began_ = 0;
    Time interrupt_ = kNever;  // as the processor was told
    bool has_woken_ = false;
};

}  // namespace okal::tasks
