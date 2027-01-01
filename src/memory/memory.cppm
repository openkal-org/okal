// openkal.memory and openkal.region: a program's memory, given out and reached for.
export module okal:memory;
import okal.library;
import :process;
import :types;

export namespace okal::memory {

inline constexpr Size kGranularity = 4096;

// A range that can be read and written; zeroed where it is asked to be. Zero where there is none.
// With an address it is the range that begins there, or none.
Size take(Process& process, Size size, Size alignment, bool zeroed, Size at = 0);
void give_back(Process& process, Size address, Size size);

Word allocate(Guard& guard, Word size, Word alignment);
void release(Guard& guard, Word address, Word size);
int info(Guard& guard, Word out);

Word reserve(Guard& guard, Word size, Word alignment, Size flags);
int commit(Guard& guard, Word address, Word size);
int decommit(Guard& guard, Word address, Word size);
int discard(Word address, Word size);

}  // namespace okal::memory
