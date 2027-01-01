module okal.alone;
import mcpplibs.openarch;
import openkal.abort;
import openkal.task;
import openkal.time;
import okal.tasks;

extern "C++" int main();

#if defined(__ARM_ARCH_PROFILE) && __ARM_ARCH_PROFILE == 'M'
extern "C" [[noreturn]] void openarch_cm_enter(void* context);
#endif

namespace okal::alone {

namespace {

arch::trap_frame* g_frame;  // of the interrupt that is being dealt with
bool g_rests;

// An interrupt may come anywhere but where the order of the tasks is being changed.
struct Machine {
    static constexpr bool kInterrupted = true;
    struct Quiet {
        Quiet() : was_(arch::interrupts_enabled()) {
            arch::enable_interrupts(false);
        }
        ~Quiet() {
            arch::enable_interrupts(was_);
            arch::fence(arch::barrier::fetch);
        }
        Quiet(const Quiet&) = delete;
        bool is_outermost() const {
            return was_;
        }
    private:
        bool was_;
    };
    static tasks::Time now() {
        return board::now();
    }
    static void interrupt_at(tasks::Time until) {
        board::interrupt_at(until);
    }
    static void rest() {
        g_rests = true;
        arch::rest();
        g_rests = false;
    }
    static void turn_to(Task& from, Task& to) {
        if (g_frame)
            arch::trap_switch(g_frame, from.context, to.context);
        else
            arch::context_switch(from.context, to.context);
    }
};

constinit tasks::Scheduler<Machine, Task> g_tasks;

void begins(void*) {
    Task& task = g_tasks.running();
    arch::enable_interrupts(true);
    task.entry(task.argument);
    {
        // Whoever waited for its end gives its place to another as soon as it runs.
        const Machine::Quiet quiet;
        task.ended = 1;
        g_tasks.wake(&task.ended, 1);
        g_tasks.stop();
    }
    for (;;) {}
}

Task* make(void (*entry)(void*), void* argument, kal_uintptr stack_size) {
    const Space space = room();
    if (stack_size > space.stack_size)
        return nullptr;
    const Machine::Quiet quiet;
    for (unsigned at = 0; at < space.count; ++at) {
        Task& task = space.tasks[at];
        if (task.is_taken)
            continue;
        task.is_taken = true;
        task.ended = 0;
        task.claim = tasks::Claim::usual;
        task.entry = entry;
        task.argument = argument;
        arch::context_init(task.context, begins, nullptr,
                           space.stacks + (at + 1) * space.stack_size);
        return &task;
    }
    return nullptr;
}

void program(void*) {
    kal_exit(main());
}

void taken(arch::trap_frame* frame) {
    if (arch::kind_of(*frame) != arch::trap_kind::interrupt)
        board::end(1, "a fault", 7);
    board::interrupt_taken();
    interrupted(*frame);
}

}  // namespace

void begin() {
    arch::enable_interrupts(false);
    arch::set_handler(taken);
    Task* const first = make(program, nullptr, 0);
    if (!first)
        board::end(1, "no room for a task", 18);
    g_tasks.first(*first);
#if defined(__ARM_ARCH_PROFILE) && __ARM_ARCH_PROFILE == 'M'
    openarch_cm_enter(&first->context);
#else
    static arch::context nobody;
    arch::context_switch(nobody, first->context);
    __builtin_unreachable();
#endif
}

void interrupted(arch::trap_frame& frame) {
    // Whoever rests looks for itself who goes on.
    if (g_rests)
        return;
    g_frame = &frame;
    g_tasks.give_way();
    g_frame = nullptr;
}

}  // namespace okal::alone

using okal::alone::g_tasks;
using okal::alone::Task;
using okal::tasks::kNever;

extern "C" {

[[noreturn]] void kal_abort(const char* message, kal_uintptr size) {
    okal::board::end(134, message, size);
}
[[noreturn]] void kal_exit(int status) {
    okal::board::end(status, nullptr, 0);
}

int kal_task_start(void (*entry)(void*), void* argument, kal_task* out) {
    return kal_task_start_sized(entry, argument, 0, out);
}
int kal_task_start_sized(void (*entry)(void*), void* argument, kal_uintptr stack_size,
                         kal_task* out) {
    if (!entry || !out)
        return kal_err_invalid;
    Task* const task = okal::alone::make(entry, argument, stack_size);
    if (!task)
        return kal_err_no_memory;
    out->h = reinterpret_cast<kal_uintptr>(task);
    g_tasks.start(*task);
    return kal_ok;
}
int kal_task_join(kal_task handle) {
    auto* const task = reinterpret_cast<Task*>(handle.h);
    if (!task || task == &g_tasks.running())
        return kal_err_invalid;
    while (!task->ended)
        g_tasks.wait(&task->ended, 0, kNever);
    task->is_taken = false;
    return kal_ok;
}
void kal_task_yield(void) {
    g_tasks.yield();
}
kal_uintptr kal_task_current(void) {
    return reinterpret_cast<kal_uintptr>(&g_tasks.running());
}
kal_uintptr kal_task_parallelism(void) {
    return 1;
}
kal_uintptr kal_task_cores(void) {
    return 1;
}
int kal_task_set_priority(kal_uintptr priority) {
    constexpr okal::tasks::Claim kClaims[] = {okal::tasks::Claim::usual, okal::tasks::Claim::low,
                                              okal::tasks::Claim::background};
    if (priority >= sizeof kClaims / sizeof *kClaims)
        return kal_err_invalid;
    g_tasks.claim(kClaims[priority]);
    return kal_ok;
}
int kal_task_wait(const kal_u32* word, kal_u32 expected, kal_duration nanoseconds) {
    if (!word || reinterpret_cast<kal_uintptr>(word) % sizeof *word)
        return kal_err_invalid;
    const kal_u64 now = okal::board::now();
    const kal_u64 until = nanoseconds && nanoseconds < kNever - now ? now + nanoseconds : kNever;
    return g_tasks.wait(word, expected, until) ? kal_ok : kal_err_again;
}
int kal_task_wake(const kal_u32* word, kal_uintptr count, kal_uintptr* woken) {
    if (!word || reinterpret_cast<kal_uintptr>(word) % sizeof *word)
        return kal_err_invalid;
    const unsigned number = g_tasks.wake(word, count);
    if (woken)
        *woken = number;
    return kal_ok;
}

kal_duration kal_time_monotonic(void) {
    return okal::board::now();
}
void kal_time_sleep(kal_duration nanoseconds) {
    if (nanoseconds)
        g_tasks.wait(nullptr, 0, okal::board::now() + nanoseconds);
}

}  // extern "C"
