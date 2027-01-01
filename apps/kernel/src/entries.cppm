// What every program finds at one address: openkal's functions, each of which asks the kernel, and
// a table of their names, by which a program is bound to them as it starts.
export module kernel.entries;
import okal.library;
import kernel.space;
import okal;

export namespace kernel::entries {

// Of each function: its name and itself, as addresses of the program's. The table is in the order
// of the names, and ends with an empty one.
struct Entry {
    okal::Size name;
    okal::Size function;
};

// Once, before the first program. And in each program's memory.
void begin();
void show(AddressSpace& space);

// Where a program finds the table.
okal::Size table();
// A function of the program's that calls another one of it with two arguments, and then asks for
// `kReturned' with what that returned.
okal::Size caller();
inline constexpr unsigned kReturned = 0x0fff'ffff;

}  // namespace kernel::entries
