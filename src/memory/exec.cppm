// openkal.exec: memory a program may write and then run, for a loader of images. There is some only
// where the place keeps programs from running what they write (`port::protect').
export module okal:exec;
import okal.library;
import :process;
import :types;

export namespace okal::exec {

inline constexpr Size kGranularity = 4096;

// What `kal_props' says of it; zero where there is none of it.
Size properties();

Word allocate(Guard& guard, Word at, Word size);
int publish(Guard& guard, Word region, Size offset, Size size);
int seal(Guard& guard, Word region, Size offset, Size size, Size flags);
int map(Guard& guard, Word region, Size offset, Size size, Word file, Size at, Size how);
void release(Guard& guard, Word region, Size size);

}  // namespace okal::exec
