module kernel.files;
import okal.library;
import kernel.pages;
import okal;

namespace kernel {

namespace {

using okal::Size;

// What tells the bytes from all others, and where in them the page begins.
using Key = std::tuple<Size, Size, Size, Size>;

std::map<Key, std::byte*>& all() {
    static auto* const pages = new std::map<Key, std::byte*>;
    return *pages;
}

}  // namespace

std::byte* filed(okal::port::Paged& from, Size at) {
    const auto [file, changed, size] = from.identity();
    const Key key{file, changed, size, at};
    if (const auto found = all().find(key); found != all().end())
        return found->second;
    std::byte* const page = Pages::take();
    if (!page)
        return nullptr;
    from.read(at, {page, kPage});
    all().emplace(key, page);
    return page;
}

bool let_go_filed() {
    return std::erase_if(all(), [](const auto& entry) {
               if (Pages::is_shared(entry.second))
                   return false;
               Pages::let_go(entry.second);
               return true;
           }) != 0;
}

}  // namespace kernel
