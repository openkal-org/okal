// What a kernel uses of the base beside openkal: tasks that run programs, and the machine's memory
// by its physical addresses. It imports no standard library, which stands on it.
export module okal.base;
import mcpplibs.openarch;
import openkal.types;
import okal.tasks;

export namespace base {

using Claim = okal::tasks::Claim;

// The base's tasks, on one processor: a task runs until it waits, or somebody is due before it
// (okal.tasks). An interrupt is taken only where a program of a user's runs, or nothing does, or
// the kernel gives way (`give_way'), so nothing else of what the kernel does is interrupted.
struct Task : okal::tasks::Entry {
    arch::context context = {};  // while it does not run
    void* storage = nullptr;     // its thread-local names
    unsigned char* stack = nullptr;
    kal_uintptr stack_size = 0;
    void (*entry)(void*) = nullptr;
    void* argument = nullptr;
    bool is_over = false, is_let_go = false;
    kal_u32 ended = 0;               // a word for whoever waits for its end
    void* owner = nullptr;           // whatever a kernel above has for it
    unsigned char* block = nullptr;  // the thread-local names' memory
    kal_uintptr block_size = 0;
};

Task& running();
// One that does not run yet, or null where there is no memory for it. It is started or dropped.
Task* make(void (*entry)(void*), void* argument, kal_uintptr stack_size);
void start(Task& task);
void drop(Task& task);
// Nobody waits for its end: it takes itself away.
void let_go(Task& task);
[[noreturn]] void end();
// Others run first, where there are any.
void yield();
// In the midst of long work, where whatever the kernel has is as it is to be: an interrupt that
// came is taken, and whoever is due before this task runs first.
void give_way();
// The running task waits for what that one has, which is due no later than itself from now on.
void hasten(Task& task);
// It gave back what others waited for: it is due when it would have been, and they go first where
// they are due before it.
void relax();
// What the running task claims of the processor.
void claim(Claim claim);
// Called before another task runs, for what a kernel above has to change with it.
void on_switch(void (*hook)(Task& next));
// Before a task goes on with a program of a user's: an interrupt ends its turn where others are
// ready, and comes as the first of those that wait for a time is to go on.
void before_program();
// What a program was interrupted by is dealt with, and whoever is due before it runs first.
void interrupted(const arch::trap_frame& why);

// What the loader brought with the kernel (Linux's initial files), or nothing.
struct Brought {
    const unsigned char* at;
    kal_uintptr size;
};
Brought brought();

// The physical address that all of the machine's memory lies before.
kal_u64 memory_end();
// Where the kernel reaches what lies at a physical address, and back.
unsigned char* at_physical(kal_u64 address);
kal_u64 physical(const void* at);

}  // namespace base
