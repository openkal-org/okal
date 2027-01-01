// What the parts of the base share of its tasks and its memory.
module okal.base:tasks;
import mcpplibs.openarch;
import openkal.types;
import okal.base;

namespace base {

// Where pages are mapped to lie in one piece. All spaces share what is there.
inline constexpr kal_uintptr kGathered = 0xffffa00000000000;

// A range nothing else uses, as the kernel reaches it; and when all of them are known, the address
// that all lie behind.
void add_memory(kal_uintptr begin, kal_uintptr end);
void begin_memory(kal_uintptr first);

// Pages that lie anywhere, as one piece of zeroed memory with nothing before or behind it: null
// where there are not so many, or it is longer than a piece may be.
void* gather(kal_uintptr size);
void scatter(void* at, kal_uintptr size);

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
void taken(const arch::trap_frame& why);
// Whether one came since this was asked last.
bool was_interrupted();
}  // namespace processor

}  // namespace base
