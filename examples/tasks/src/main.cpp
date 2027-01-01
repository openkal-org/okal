// A task measures every 10 ms, and another one says what came: as much of a kernel as a sensor
// needs. Nothing here knows the board, and nothing is given out.
import okal.alone;
import openkal.task;
import openkal.time;
import openkal.types;

void say(const char* text);  // the board's

namespace {

constinit okal::alone::Room<2, 768> g_room;
constinit kal_u32 g_count = 0;

constexpr kal_u32 kTimes = 10;
constexpr kal_u64 kEvery = 10'000'000;

void measures(void*) {
    kal_u64 next = kal_time_monotonic();
    while (g_count < kTimes) {
        next += kEvery;
        kal_time_sleep(next - kal_time_monotonic());
        ++g_count;
        kal_task_wake(&g_count, 1, nullptr);
    }
}

}  // namespace

okal::alone::Space okal::room() {
    return g_room;
}

int main() {
    kal_task task;
    if (kal_task_start(measures, nullptr, &task) != kal_ok)
        return 1;
    const kal_u64 begun = kal_time_monotonic();
    for (kal_u32 seen = 0; seen < kTimes; seen = g_count) {
        kal_task_wait(&g_count, seen, 0);
        say(".");
    }
    kal_task_join(task);
    const kal_u64 took = kal_time_monotonic() - begun;
    const bool is_right = took >= kTimes * kEvery && took < 2 * kTimes * kEvery;
    say(is_right ? "\n10 in 100 ms\n" : "\nnot in time\n");
    return !is_right;
}
