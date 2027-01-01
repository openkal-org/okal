// What a kernel uses of the base beside openkal: tasks that run programs, and the machine's memory
// by its physical addresses. It imports no standard library, which stands on it.
export module okal.base;
import mcpplibs.openarch;
import openkal.types;

export namespace base {

// The base's tasks, on one processor: a task runs until it waits, yields or ends. An interrupt is
// taken only where a program of a user's runs, or nothing does, so what the kernel does is never
// interrupted.
struct Task {
    arch::context context = {};  // while it does not run
    void* storage = nullptr;     // its thread-local names
    unsigned char* stack = nullptr;
    kal_uintptr stack_size = 0;
    void (*entry)(void*) = nullptr;
    void* argument = nullptr;
    Task* next = nullptr;           // in the list it is in
    const kal_u32* word = nullptr;  // what it waits at
    kal_u64 until = ~kal_u64{0};
    bool is_late = false, is_over = false, is_let_go = false;
    Task* joins = nullptr;           // who waits for its end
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
// Called before another task runs, for what a kernel above has to change with it.
void on_switch(void (*hook)(Task& next));
// Before a task goes on with a program of a user's: an interrupt ends its turn where others wait
// for one, and comes as the first of those that wait for a time is to go on.
void before_program();
// What a program was interrupted by is dealt with, and the others have their turn.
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
