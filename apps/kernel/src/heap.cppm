// The kernel's own memory, out of the base's: what `new' gives here.
//
// A part is kept. An allocation that cannot say it failed has that where there is no other, and
// one that can (`std::nothrow') does not. Before the part is whole again nothing is made for a
// program (`port::is_short'), so what is under way comes to its end.
export module kernel.heap;
import okal.library;

export namespace kernel::heap {

bool is_short();
// A number for each page of the machine, of whoever has the page: how many share it, or how many
// pages there are from it on.
std::uint32_t& of_page(const void* page);
// The machine ends, for its kernel cannot go on.
[[noreturn]] void fail();

}  // namespace kernel::heap
