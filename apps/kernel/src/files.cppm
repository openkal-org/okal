// Pages of files that programs have in their memory. Every program that has the same part of a file
// has the same page; it stays for the next one, as long as there is memory enough.
export module kernel.files;
import okal.library;
import okal;

export namespace kernel {

// The page with these bytes of it, which the caller shares; null where there is no memory.
std::byte* filed(okal::port::Paged& from, okal::Size at);

// Gives back what no program has now; whether that was anything.
bool let_go_filed();

}  // namespace kernel
