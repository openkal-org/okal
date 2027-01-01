// What the parts of the base share of its tasks.
#pragma once
#include <okal/base.h>

namespace base {

// Before anything else of a task is used.
void begin_tasks();

// A block for thread-local names, in zeroed memory; its address as the compiler uses it.
void* storage(unsigned char* block);
kal_uintptr storage_size();

// What each processor does in its own way, beside what openarch has for all.
namespace processor {
void begin_interrupts();
// An interrupt at this moment, at the latest.
void interrupt_at(kal_u64 nanoseconds);
// What came while a program ran.
void taken(const arch_trap_frame& why);
}  // namespace processor

}  // namespace base
