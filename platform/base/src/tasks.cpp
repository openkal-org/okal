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

constexpr kal_u64 kNever = ~kal_u64{0};
// So long a task goes on with its program where others could run.
constexpr kal_u64 kTurn = 4'000'000;

struct List {
    Task* first = nullptr;
    Task* last = nullptr;

    void add(Task& task) {
        task.next = nullptr;
        (last ? last->next : first) = &task;
        last = &task;
    }
    Task* take() {
        Task* const task = first;
        if (task && !(first = task->next))
            last = nullptr;
        return task;
    }
    void remove(Task& task) {
        Task* before = nullptr;
        for (Task* at = first; at; before = at, at = at->next) {
            if (at != &task)
                continue;
            (before ? before->next : first) = at->next;
            if (last == at)
                last = before;
            return;
        }
    }
};

Task g_first;
Task* g_running = &g_first;
Task* g_gone = nullptr;  // its stack was still in use as it ended
List g_ready, g_waiting;
void (*g_hook)(Task&) = nullptr;
kal_u64 g_turn_ends = 0;       // the running task's
kal_u64 g_interrupt = kNever;  // when the next one is to come, as the processor was told

void free(Task* task) {
    base::scatter(task->stack, task->stack_size);
    kal_free(task->block, task->block_size, 64);
    kal_free(task, sizeof(Task), alignof(Task));
}

void wake_late(kal_u64 now) {
    for (Task* at = g_waiting.first; at;) {
        Task* const next = at->next;
        if (at->until <= now) {
            g_waiting.remove(*at);
            at->is_late = true;
            g_ready.add(*at);
        }
        at = next;
    }
}

kal_u64 first_to_wake() {
    kal_u64 until = kNever;
    for (const Task* at = g_waiting.first; at; at = at->next)
        if (at->until < until)
            until = at->until;
    return until;
}

void interrupt_at(kal_u64 until) {
    g_interrupt = until;
    base::processor::interrupt_at(until);
}

// Runs whoever is first; the running task is in a list, or nowhere if it is over.
void others() {
    Task* next = nullptr;
    for (;;) {
        if (g_waiting.first)
            wake_late(kal_time_monotonic());
        if ((next = g_ready.take()))
            break;
        interrupt_at(first_to_wake());
        arch::rest();
    }
    g_turn_ends = kal_time_monotonic() + kTurn;
    if (next == g_running)
        return;
    Task& from = *g_running;
    g_running = next;
    if (g_hook)
        g_hook(*next);
    arch::set_tls(next->storage);
    arch::context_switch(from.context, next->context);
    // Here the task that left goes on, and whoever ran before it may be over.
    if (g_gone)
        free(g_gone), g_gone = nullptr;
}

}  // namespace

void base::begin_tasks() {
    g_first.block_size = storage_size();
    g_first.block = static_cast<unsigned char*>(kal_alloc(g_first.block_size, 64));
    if (!g_first.block)
        kal_abort("okal: no memory for the first task", 34);
    g_first.storage = storage(g_first.block);
    arch::set_tls(g_first.storage);
}

base::Task& base::running() {
    return *g_running;
}
void base::on_switch(void (*hook)(Task&)) {
    g_hook = hook;
}

void base::before_program() {
    const kal_u64 now = kal_time_monotonic(), wakes = first_to_wake();
    const kal_u64 until = g_ready.first && g_turn_ends < wakes ? g_turn_ends : wakes;
    // One that comes too early costs little, and to tell the processor costs more than a call does.
    if (g_interrupt <= now || g_interrupt > until)
        interrupt_at(until);
}

void base::interrupted(const arch::trap_frame& why) {
    processor::taken(why);
    wake_late(kal_time_monotonic());
    if (g_ready.first)
        yield();
}

// Where a task begins, on its own stack.
[[noreturn]] static void begins(void*) {
    if (g_gone)
        free(g_gone), g_gone = nullptr;
    g_running->entry(g_running->argument);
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
    g_ready.add(task);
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
    Task& task = *g_running;
    task.is_over = true;
    if (task.joins)
        g_ready.add(*task.joins);
    if (task.is_let_go)
        g_gone = &task;
    others();
    __builtin_unreachable();
}

void base::yield() {
    g_ready.add(*g_running);
    others();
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
    if (!task || task == g_running)
        return kal_err_invalid;
    if (!task->is_over) {
        task->joins = g_running;
        others();
    }
    free(task);
    return kal_ok;
}
void kal_task_yield(void) {
    base::yield();
}
kal_uintptr kal_task_current(void) {
    return reinterpret_cast<kal_uintptr>(g_running);
}
int kal_task_stack(void** begin, kal_uintptr* size) {
    if (!begin || !size)
        return kal_err_invalid;
    extern unsigned char okal_stack[], okal_stack_end[];
    const bool is_first = g_running == &g_first;
    *begin = is_first ? okal_stack : g_running->stack;
    *size =
        is_first ? static_cast<kal_uintptr>(okal_stack_end - okal_stack) : g_running->stack_size;
    return kal_ok;
}
kal_uintptr kal_task_parallelism(void) {
    return 1;
}
kal_uintptr kal_task_cores(void) {
    return 1;
}
int kal_task_set_priority(kal_uintptr priority) {
    return priority <= 2 ? kal_err_not_supported : kal_err_invalid;
}

int kal_task_wait(const kal_u32* word, kal_u32 expected, kal_duration nanoseconds) {
    if (!word || reinterpret_cast<kal_uintptr>(word) % sizeof *word)
        return kal_err_invalid;
    if (*const_cast<const volatile kal_u32*>(word) != expected)
        return kal_ok;
    Task& task = *g_running;
    const kal_u64 now = kal_time_monotonic();
    task.word = word;
    task.until = nanoseconds && nanoseconds < kNever - now ? now + nanoseconds : kNever;
    task.is_late = false;
    g_waiting.add(task);
    others();
    task.word = nullptr;
    return task.is_late ? kal_err_again : kal_ok;
}
int kal_task_wake(const kal_u32* word, kal_uintptr count, kal_uintptr* woken) {
    if (!word || reinterpret_cast<kal_uintptr>(word) % sizeof *word)
        return kal_err_invalid;
    kal_uintptr number = 0;
    for (Task* at = g_waiting.first; at && number < count;) {
        Task* const next = at->next;
        if (at->word == word) {
            g_waiting.remove(*at);
            g_ready.add(*at);
            ++number;
        }
        at = next;
    }
    if (woken)
        *woken = number;
    return kal_ok;
}

// The others run meanwhile.
void kal_time_sleep(kal_duration nanoseconds) {
    const kal_u32 nothing = 0;
    if (nanoseconds)
        kal_task_wait(&nothing, 0, nanoseconds);
}

}  // extern "C"
