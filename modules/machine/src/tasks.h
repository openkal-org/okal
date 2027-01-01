// The base's tasks, on one processor: a task runs until it waits, yields or ends. An interrupt is
// taken only where a program of a user's runs, or nothing does, so what the kernel does is never
// interrupted.
#pragma once
#include <openkal/types.h>

namespace base {

struct Task {
    kal_uintptr stack_pointer = 0;  // while it does not run
    kal_uintptr storage = 0;        // its thread-local names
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

// Before anything else of a task is used.
void begin_tasks();
Task& running();
Task* start(void (*entry)(void*), void* argument, kal_uintptr stack_size);
// Nobody waits for its end: it takes itself away.
void let_go(Task& task);
[[noreturn]] void end();
// Others run first, where there are any.
void yield();
// Called before another task runs and after, for what a kernel above has to change with it.
void on_switch(void (*hook)(Task& next));

// What the processor does for it.
namespace processor {
void begin_interrupts();
// Saves one and goes on with the other.
void go(Task& from, Task& to);
// A stack on which the task begins.
kal_uintptr first(Task& task);
// A block for thread-local names, in zeroed memory; its address as the compiler uses it.
kal_uintptr storage(unsigned char* block);
kal_uintptr storage_size();
void use_storage(kal_uintptr address);
// An interrupt at this moment, at the latest; and sleeps until there is any.
void interrupt_at(kal_u64 nanoseconds);
void rest();
}  // namespace processor

}  // namespace base
