// An interrupt at each instruction of what tasks ask of their kernel.
//
// The clock of this processor goes on by the same time with each instruction, so a run is the same
// every time. One task asks for everything there is: it wakes another and waits for its answer,
// starts one and waits for its end, waits in vain, gives way, claims more and less, and waits for
// the one that sleeps until the alarm. The whole is done again and again, each time with the alarm
// one instruction further into it. Whatever it fell upon, everybody did what they were to do, as
// often as they were to, and nobody was woken late.
import mcpplibs.openarch;
import okal.alone;
import okal.tasks;
import openkal.task;
import openkal.time;
import openkal.types;

void say(const char* text);  // the board's

namespace {

constinit okal::alone::Room<6, 1024> g_room;

constexpr kal_u64 kEach = 128;  // nanoseconds of an instruction (build.mcpp)
constexpr kal_u64 kTick =
    100;  // and of the clock that the alarm goes by, which is why one falls a little beside it
constexpr kal_u64 kSecond = 1'000'000'000;
constexpr unsigned kMost = 8192;  // instructions of a round
constexpr unsigned kWait = 600;   // more of them than it takes to begin to wait
constexpr unsigned kLate = 1000;  // and as late the one who sleeps may run at most
constexpr unsigned kQuiet = 400;  // as many as the kernel may keep an interrupt waiting for
volatile kal_u64* const kAlarm = reinterpret_cast<kal_u64*>(0x02004000);

kal_u64 instructions() {
    kal_u64 now;
    asm volatile("csrr %0, mcycle" : "=r"(now));
    return now / kEach;
}
// Returns a few instructions later than that, always as many.
[[gnu::noinline]] void pass(kal_u64 until) {
    const kal_u64 now = instructions();
    if (now >= until)  // as in the first round, in which all tasks begin
        return;
    const kal_u64 left = until - now;
    asm volatile(R"(
        andi t1, %0, 1
        srli t0, %0, 1
        beqz t1, 1f
        nop
    1:  addi t0, t0, -1
        bnez t0, 1b
    )"
                 :
                 : "r"(left)
                 : "t0", "t1");
}

void number(kal_u64 value) {
    char text[21];
    unsigned at = sizeof text - 1;
    text[at] = 0;
    do
        text[--at] = static_cast<char>('0' + value % 10);
    while (value /= 10);
    say(text + at);
}

// When the first interrupt of a round was taken that came no earlier than the alarm.
kal_u64 g_alarm = ~kal_u64{0}, g_taken;
void taken(arch::trap_frame* frame) {
    if (const kal_u64 now = instructions(); !g_taken && now >= g_alarm)
        g_taken = now;
    if (arch::kind_of(*frame) != arch::trap_kind::interrupt)
        okal::board::end(1, "a fault\n", 8);
    okal::board::interrupt_taken();
    okal::alone::interrupted(*frame);
}

void store(kal_u32& word, kal_u32 value) {
    __atomic_store_n(&word, value, __ATOMIC_SEQ_CST);
}
kal_u32 load(const kal_u32& word) {
    return __atomic_load_n(&word, __ATOMIC_SEQ_CST);
}
// Until the word holds that; false where nobody woke this one for it, though the word may hold it.
bool comes(const kal_u32& word, kal_u32 value) {
    for (kal_u32 seen; (seen = load(word)) != value;)
        if (kal_task_wait(&word, seen, kSecond) != kal_ok)
            return false;
    return true;
}
void tell(kal_u32& word, kal_u32 value) {
    store(word, value);
    kal_task_wake(&word, 1, nullptr);
}

// Is always ready, and claims the least.
void computes(void*) {
    kal_task_set_priority(2);
    for (volatile kal_u32 count = 0;;)
        count = count + 1;
}
// Sleeps in each round until the alarm.
kal_u64 g_until, g_ran_at;
kal_u32 g_round, g_slept;
void sleeps(void*) {
    for (kal_u32 round = 1;; ++round) {
        while (load(g_round) != round)
            kal_task_wait(&g_round, round - 1, 0);
        kal_time_sleep(g_until - kal_time_monotonic());
        g_ran_at = instructions();
        tell(g_slept, round);
    }
}
// Answers each round.
kal_u32 g_asked, g_answered;
void answers(void*) {
    for (kal_u32 round = 1;; ++round) {
        while (load(g_asked) != round)
            kal_task_wait(&g_asked, round - 1, 0);
        tell(g_answered, round);
    }
}

kal_u32 g_began, g_nobody;
// What a round is made of; or what of it was not so.
const char* asks(kal_u32 round, kal_uintptr claim) {
    tell(g_asked, round);
    if (!comes(g_answered, round))
        return "no answer came";
    if (kal_task_wait(&g_nobody, 1, 0) != kal_ok)
        return "it waited at a word that holds something else";
    kal_task task{}, next{};
    const auto begins = [](void* which) {
        g_began += static_cast<kal_u32>(reinterpret_cast<kal_uintptr>(which));
    };
    if (kal_task_start(begins, reinterpret_cast<void*>(1), &task) != kal_ok)
        return "no task was started";
    kal_task_set_priority(1 - claim);
    kal_task_yield();
    kal_task_set_priority(claim);
    // The second one has the place of the first.
    if (kal_task_join(task) != kal_ok ||
        kal_task_start(begins, reinterpret_cast<void*>(1), &next) != kal_ok || next.h != task.h ||
        kal_task_join(next) != kal_ok || g_began != 2 * round)
        return "the tasks that were started did not run once each";
    constexpr kal_u64 kShort = 100 * kEach;
    const kal_u64 before = kal_time_monotonic();
    if (kal_task_wait(&g_nobody, 0, kShort) != kal_err_again)
        return "somebody woke it where nobody was to";
    return kal_time_monotonic() - before < kShort ? "it waited for too short a time" : nullptr;
}

// Which instructions of a round an interrupt was taken at.
struct Places {
    unsigned char bits[kMost / 8] = {};
    unsigned first = kMost, last = 0;
    void add(kal_u64 place) {
        if (place >= kMost)
            return;
        bits[place / 8] = static_cast<unsigned char>(bits[place / 8] | 1 << place % 8);
        first = place < first ? static_cast<unsigned>(place) : first;
        last = place > last ? static_cast<unsigned>(place) : last;
    }
    void clear() {
        for (unsigned char& byte : bits)
            byte = 0;
        first = kMost, last = 0;
    }
    bool has(unsigned place) const {
        return bits[place / 8] >> place % 8 & 1;
    }
};
constinit Places g_places;

const char* sweep(kal_u32& round, kal_uintptr claim, unsigned& length) {
    kal_task_set_priority(claim);
    for (unsigned further = 1; further < kMost; ++further) {
        ++round;
        // The ticks of the clock are a little less than an instruction: what one round misses
        // another has.
        g_until = kal_time_monotonic() + (3 * kWait + further) * kEach + round % 4 * kTick;
        tell(g_round, round);
        kal_time_sleep(kWait * kEach);  // the other one sleeps by then
        const kal_u64 alarm = g_alarm = g_until / kEach;
        g_taken = 0;
        pass(alarm - further);
        const kal_u64 begun = instructions();
        const char* const wrong = asks(round, claim);
        const kal_u64 over = instructions();
        if (wrong)
            return wrong;
        // At the last the alarm falls where this one is about to wait for the other.
        if (!comes(g_slept, round))
            return "the one who slept did not wake it";
        if (g_ran_at > alarm + kLate)
            return "the one who slept ran too late";
        if (g_taken > begun)
            g_places.add(g_taken - begun);
        if (over < alarm) {
            length = static_cast<unsigned>(over - begun);
            if (alarm - over > kWait)
                return nullptr;
        }
    }
    return "a round takes too long";
}

}  // namespace

okal::alone::Space okal::room() {
    return g_room;
}

int main() {
    arch::set_handler(taken);
    kal_task sleeper{}, answerer{}, other{};
    if (kal_task_start(sleeps, nullptr, &sleeper) != kal_ok ||
        kal_task_start(answers, nullptr, &answerer) != kal_ok ||
        kal_task_start(computes, nullptr, &other) != kal_ok)
        return 1;
    kal_u32 round = 0;
    constexpr kal_uintptr kClaims[] = {1, 0};
    for (const kal_uintptr claim : kClaims) {
        unsigned length = 0;
        g_places.clear();
        unsigned count = 0, quiet = 0;
        // Until no place is new twice in a row: the alarm falls a little beside where it is set.
        for (unsigned same = 0; same < 2;) {
            if (const char* const wrong = sweep(round, claim, length)) {
                say("round "), number(round), say(": "), say(wrong), say("\n");
                return 1;
            }
            const unsigned had = count;
            count = quiet = 0;
            for (unsigned place = g_places.first, before = place; place <= g_places.last; ++place)
                if (g_places.has(place)) {
                    ++count;
                    quiet = place - before > quiet ? place - before : quiet;
                    before = place;
                }
            same = count == had ? same + 1 : 0;
        }
        say(claim == 0 ? "usual: " : "low: ");
        number(length), say(" instructions, interrupts taken at all "), number(count);
        say(" places where they are, "), number(quiet), say(" apart at most\n");
        if (quiet > kQuiet) {
            say("the kernel keeps an interrupt waiting for too long\n");
            return 1;
        }
    }
    return 0;
}
