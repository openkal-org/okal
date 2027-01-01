// openkal.task for the kernel itself.
module okal.base;
import mcpplibs.openarch;
import openkal.abort;
import openkal.memory;
import openkal.task;
import openkal.time;
import :tasks;

namespace {

using base::Task;
using okal::tasks::kNever;
using okal::tasks::Time;

Task g_first;
Task* g_gone = nullptr;  // its stack was still in use as it ended
void (*g_hook)(Task&) = nullptr;

void free(Task* task) {
    base::scatter(task->stack, task->stack_size);
    kal_free(task->block, task->block_size, 64);
    kal_free(task, sizeof(Task), alignof(Task));
}
void free_gone() {
    if (g_gone)
        free(g_gone), g_gone = nullptr;
}

struct Machine {
    // The kernel takes interrupts only where it asks for them.
    static constexpr bool kInterrupted = false;
    struct Quiet {
        constexpr Quiet() {}
    };
    static Time now() {
        return kal_time_monotonic();
    }
    static void interrupt_at(Time until) {
        base::processor::interrupt_at(until);
    }
    static void rest() {
        arch::rest();
    }
    static void turn_to(Task& from, Task& to) {
        if (g_hook)
            g_hook(to);
        arch::set_tls(to.storage);
        arch::context_switch(from.context, to.context);
        // Here the task that left goes on, and whoever ran before it may be over.
        free_gone();
    }
};
constexpr unsigned kLines = 64;
constinit okal::tasks::Scheduler<Machine, Task, kLines> g_tasks;

}  // namespace

void base::begin_tasks() {
    g_tasks.first(g_first);
    g_first.block_size = storage_size();
    g_first.block = static_cast<unsigned char*>(kal_alloc(g_first.block_size, 64));
    if (!g_first.block)
        kal_abort("okal: no memory for the first task", 34);
    g_first.storage = storage(g_first.block);
    arch::set_tls(g_first.storage);
}

base::Task& base::running() {
    return g_tasks.running();
}
void base::on_switch(void (*hook)(Task&)) {
    g_hook = hook;
}

void base::before_program() {
    g_tasks.go_on();
}
void base::interrupted(const arch::trap_frame& why) {
    processor::taken(why);
    g_tasks.give_way();
}
void base::give_way() {
    arch::take_interrupts();
    if (processor::was_interrupted() || g_tasks.has_woken())
        g_tasks.give_way();
}
void base::yield() {
    g_tasks.yield();
}
void base::hasten(Task& task) {
    g_tasks.hasten(task);
}
void base::relax() {
    g_tasks.relax();
}
void base::claim(Claim claim) {
    g_tasks.claim(claim);
}

// Where a task begins, on its own stack.
[[noreturn]] static void begins(void*) {
    free_gone();
    Task& task = base::running();
    task.entry(task.argument);
    base::end();
}

base::Task* base::make(void (*entry)(void*), void* argument, kal_uintptr stack_size) {
    constexpr kal_uintptr kLeast = 16 << 10, kUnit = 4096;
    auto* const task = static_cast<Task*>(kal_alloc(sizeof(Task), alignof(Task)));
    if (!task)
        return nullptr;
    *task = Task{};
    task->stack_size = ((stack_size < kLeast ? kLeast : stack_size) + kUnit - 1) & ~(kUnit - 1);
    task->stack = static_cast<unsigned char*>(base::gather(task->stack_size));
    task->block_size = storage_size();
    task->block = static_cast<unsigned char*>(kal_alloc(task->block_size, 64));
    if (!task->stack || !task->block) {
        free(task);
        return nullptr;
    }
    task->storage = storage(task->block);
    task->entry = entry;
    task->argument = argument;
    arch::context_init(task->context, begins, nullptr, task->stack + task->stack_size);
    return task;
}
void base::start(Task& task) {
    g_tasks.start(task);
}
void base::drop(Task& task) {
    free(&task);
}

void base::let_go(Task& task) {
    if (task.is_over)
        free(&task);
    else
        task.is_let_go = true;
}

void base::end() {
    Task& task = running();
    task.is_over = true;
    task.ended = 1;
    g_tasks.wake(&task.ended, 1);
    if (task.is_let_go)
        g_gone = &task;
    g_tasks.stop();
    __builtin_unreachable();
}

extern "C" {

int kal_task_start(void (*entry)(void*), void* argument, kal_task* out) {
    return kal_task_start_sized(entry, argument, 0, out);
}
int kal_task_start_sized(void (*entry)(void*), void* argument, kal_uintptr stack_size,
                         kal_task* out) {
    if (!entry || !out)
        return kal_err_invalid;
    constexpr kal_uintptr kUsual = 1 << 20;
    Task* const task = base::make(entry, argument, stack_size < kUsual ? kUsual : stack_size);
    if (!task)
        return kal_err_no_memory;
    base::start(*task);
    out->h = reinterpret_cast<kal_uintptr>(task);
    return kal_ok;
}
int kal_task_join(kal_task handle) {
    auto* const task = reinterpret_cast<Task*>(handle.h);
    if (!task || task == &g_tasks.running())
        return kal_err_invalid;
    while (!task->is_over)
        g_tasks.wait(&task->ended, 0, kNever);
    free(task);
    return kal_ok;
}
void kal_task_yield(void) {
    base::yield();
}
kal_uintptr kal_task_current(void) {
    return reinterpret_cast<kal_uintptr>(&g_tasks.running());
}
int kal_task_stack(void** begin, kal_uintptr* size) {
    if (!begin || !size)
        return kal_err_invalid;
    extern unsigned char okal_stack[], okal_stack_end[];
    const Task& task = g_tasks.running();
    const bool is_first = &task == &g_first;
    *begin = is_first ? okal_stack : task.stack;
    *size = is_first ? static_cast<kal_uintptr>(okal_stack_end - okal_stack) : task.stack_size;
    return kal_ok;
}
kal_uintptr kal_task_parallelism(void) {
    return 1;
}
kal_uintptr kal_task_cores(void) {
    return 1;
}
int kal_task_set_priority(kal_uintptr priority) {
    constexpr base::Claim kClaims[] = {base::Claim::usual, base::Claim::low,
                                       base::Claim::background};
    if (priority >= sizeof kClaims / sizeof *kClaims)
        return kal_err_invalid;
    base::claim(kClaims[priority]);
    return kal_ok;
}

int kal_task_wait(const kal_u32* word, kal_u32 expected, kal_duration nanoseconds) {
    if (!word || reinterpret_cast<kal_uintptr>(word) % sizeof *word)
        return kal_err_invalid;
    const Time now = kal_time_monotonic();
    const Time until = nanoseconds && nanoseconds < kNever - now ? now + nanoseconds : kNever;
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

// The others run meanwhile.
void kal_time_sleep(kal_duration nanoseconds) {
    if (nanoseconds)
        g_tasks.wait(nullptr, 0, kal_time_monotonic() + nanoseconds);
}

}  // extern "C"
