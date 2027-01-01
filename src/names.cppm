// openkal's functions as a program calls them, over the kernel.
export module okal.names;
import okal.library;
import okal;

export namespace okal::names {

// The first eight arguments, and the address of those that follow.
using Function = Word (*)(Word, Word, Word, Word, Word, Word, Word, Word, Word);

struct Name {
    const char* name;
    Function function;
};
// In the order of their names, so that a place has a number for each.
std::span<const Name> all();

}  // namespace okal::names
