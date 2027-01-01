// Each case says its name as it holds; the program ends with the number of the first that does not.
import okal.alone;
import openkal.task;
import openkal.time;
import openkal.types;

void say(const char* text);  // the board's

namespace {

constinit okal::alone::Room<5, 1024> g_room;

constexpr kal_u64 kMillisecond = 1'000'000;

kal_task started(void (*entry)(void*), void* argument = nullptr) {
    kal_task task{};
    if (kal_task_start(entry, argument, &task) != kal_ok)
        say("no task could be started\n");
    return task;
}

// Two that never wait, and the one that began them, go on all the same.
bool takes_turns() {
    static volatile kal_u32 turns[2];
    static volatile bool is_over;
    const auto computes = [](void* which) {
        while (!is_over)
            turns[reinterpret_cast<kal_uintptr>(which)] =
                turns[reinterpret_cast<kal_uintptr>(which)] + 1;
    };
    const kal_task one = started(computes, nullptr),
                   other = started(computes, reinterpret_cast<void*>(1));
    const kal_u64 begun = kal_time_monotonic();
    kal_time_sleep(50 * kMillisecond);
    const kal_u64 took = kal_time_monotonic() - begun;
    const kal_u32 seen[] = {turns[0], turns[1]};
    kal_time_sleep(30 * kMillisecond);
    const bool both = turns[0] > seen[0] && turns[1] > seen[1];
    is_over = true;
    kal_task_join(one), kal_task_join(other);
    return both && took >= 50 * kMillisecond && took < 70 * kMillisecond;
}

// A number that goes back and forth between two tasks, each waiting for the other's.
kal_u32 g_number;
constexpr kal_u32 kTimes = 20'000;
void counts_from(kal_u32 first) {
    for (kal_u32 at = first; at < kTimes; at += 2) {
        for (kal_u32 seen; (seen = __atomic_load_n(&g_number, __ATOMIC_SEQ_CST)) != at;)
            kal_task_wait(&g_number, seen, 0);
        __atomic_store_n(&g_number, at + 1, __ATOMIC_SEQ_CST);
        kal_task_wake(&g_number, 1, nullptr);
    }
}
bool is_woken() {
    const kal_task other = started([](void*) { counts_from(1); });
    counts_from(0);
    kal_task_join(other);
    return g_number == kTimes;
}

// There is room for five tasks, and again as they are over.
bool is_given_back() {
    static kal_u32 count;
    const auto counts = [](void*) { __atomic_fetch_add(&count, 1, __ATOMIC_SEQ_CST); };
    constexpr kal_u32 kRounds = 1000;
    for (kal_u32 round = 0; round < kRounds; ++round) {
        kal_task tasks[4];
        for (kal_task& task : tasks)
            task = started(counts);
        kal_task more;
        if (kal_task_start(counts, nullptr, &more) != kal_err_no_memory)
            return false;
        for (const kal_task task : tasks)
            kal_task_join(task);
    }
    return count == 4 * kRounds;
}

// One waits no longer than it said, and one that claims little lets others go first.
bool is_late() {
    const kal_u32 word = 0;
    const kal_u64 begun = kal_time_monotonic();
    if (kal_task_wait(&word, 0, 5 * kMillisecond) != kal_err_again ||
        kal_time_monotonic() - begun < 5 * kMillisecond)
        return false;
    static volatile kal_u32 usual, background;
    static volatile bool is_over;
    const kal_task one = started([](void*) {
        while (!is_over)
            usual = usual + 1;
    }),
                   other = started([](void*) {
                       kal_task_set_priority(2);
                       while (!is_over)
                           background = background + 1;
                   });
    kal_time_sleep(300 * kMillisecond);
    is_over = true;
    kal_task_join(one), kal_task_join(other);
    return usual > 10 * background;
}

}  // namespace

okal::alone::Space okal::room() {
    return g_room;
}

int main() {
    constexpr struct {
        const char* name;
        bool (*holds)();
    } kCases[] = {
        {"tasks that never wait take turns\n", takes_turns},
        {"whoever waits at a word is woken\n", is_woken},
        {"the room of a task that is over is another's\n", is_given_back},
        {"a wait has an end, and a claim counts\n", is_late},
    };
    int number = 0;
    for (const auto& [name, holds] : kCases) {
        ++number;
        if (!holds()) {
            say("does not hold: ");
            say(name);
            return number;
        }
        say(name);
    }
    return 0;
}
