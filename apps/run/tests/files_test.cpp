// What the machine gets, byte for byte.
import std;
import mcpplibs.mtest;
import okal.run;

using namespace okal::run;
using namespace mcpplibs::mtest;

namespace {

template <class Value>
void put(std::string& file, std::size_t at, Value value) {
    if (file.size() < at + sizeof value)
        file.resize(at + sizeof value);
    std::memcpy(file.data() + at, &value, sizeof value);
}

struct Part {
    std::uint64_t address;
    std::string bytes;
};
// An executable whose parts lie behind its headers, in the order they are given.
std::string linked(const std::vector<Part>& parts, std::string_view mark = {}) {
    constexpr std::size_t kHeaders = 64, kHeader = 56;
    std::string file = "\177ELF\2\1\1";
    file.resize(8);
    file += mark;
    put(file, 0x20, std::uint64_t{kHeaders});
    put(file, 0x36, static_cast<std::uint16_t>(kHeader));
    put(file, 0x38, static_cast<std::uint16_t>(parts.size()));
    std::size_t at = kHeaders, bytes = kHeaders + kHeader * parts.size();
    file.resize(bytes);
    for (const Part& part : parts) {
        put(file, at, std::uint32_t{1});
        put(file, at + 0x08, std::uint64_t{bytes});
        put(file, at + 0x18, part.address);
        put(file, at + 0x20, std::uint64_t{part.bytes.size()});
        put(file, at + 0x28, std::uint64_t{part.bytes.size() + 100});
        at += kHeader;
        bytes += part.bytes.size();
    }
    for (const Part& part : parts)
        file += part.bytes;
    return file;
}

UTest asks{"what an image says it needs", [] {
               constexpr std::uint64_t kCore = 0x5f;
               const auto image = [](std::uint64_t interfaces) {
                   std::string note;
                   put(note, 0, std::uint32_t{8});
                   put(note, 4, std::uint32_t{16});
                   put(note, 8, std::uint32_t{1});
                   note += std::string_view("OPENKAL", 8);
                   put(note, 28, interfaces);
                   std::string file = linked({{0, note}}, {"\0OPENKAL", 8});
                   put(file, 64, std::uint32_t{4});
                   return file;
               };
               "the features of the interfaces beyond those of every kernel"_test = [&] {
                   expect(needs(image(kCore)) == std::vector<std::string_view>{});
                   expect(needs(image(kCore | 3 << 11 | 1 << 21)) ==
                          std::vector<std::string_view>{"connections", "events"});
               };
               "nothing of a file that is no image, or not whole"_test = [&] {
                   expect(!needs(linked({{0, "bytes"}})));
                   const std::string whole = image(kCore);
                   for (std::size_t size = 0; size < whole.size(); ++size)
                       expect(!needs(std::string_view(whole).substr(0, size))) << size;
               };
           }};

UTest lies{"a linked file as it lies in memory", [] {
               "its parts lie where their addresses say, with zeros between"_test = [] {
                   const auto bytes = as_it_lies(linked({{0x2004, "later"}, {0x2000, "one"}}));
                   expect(fatal(bytes.has_value()));
                   expect(eq(*bytes, std::string("one\0later", 9)));
               };
               "one that is cut off is refused"_test = [] {
                   const std::string whole = linked({{0x1000, "bytes"}});
                   for (const std::size_t size :
                        {std::size_t{0}, std::size_t{63}, std::size_t{100}, whole.size() - 1})
                       expect(!as_it_lies(std::string_view(whole).substr(0, size))) << size;
               };
               "one whose parts lie far from one another is refused"_test = [] {
                   expect(!as_it_lies(linked({{0, "a"}, {std::uint64_t{1} << 40, "b"}})));
                   expect(!as_it_lies(linked({{0, "a"}, {~std::uint64_t{0}, "b"}})));
               };
               "an image of openkal is put there by its loader"_test = [] {
                   expect(is_linked(linked({{0x1000, "a"}})));
                   expect(!is_linked(linked({{0x1000, "a"}}, std::string_view("\0OPENKAL", 8))));
                   expect(!is_linked("PK\3\4"));
               };
           }};

UTest archives{"the archive of files", [] {
                   "has the directories first, then each file, and its end"_test = [] {
                       const std::vector<File> files{{"okal/loader", "abc"}, {"bin/a", "12345"}};
                       const std::string all = archive(files);
                       std::vector<std::string> names;
                       for (std::size_t at = 0; at < all.size();) {
                           expect(fatal(all.compare(at, 6, "070701") == 0)) << at;
                           const auto field = [&](unsigned which) {
                               return std::stoul(all.substr(at + 6 + which * 8, 8), nullptr, 16);
                           };
                           const std::size_t size = field(6), name = field(11);
                           names.push_back(all.substr(at + 110, name - 1));
                           const std::size_t bytes = (at + 110 + name + 3) / 4 * 4;
                           if (names.back() == "bin/a")
                               expect(eq(all.substr(bytes, size), std::string("12345")));
                           at = (bytes + size + 3) / 4 * 4;
                       }
                       expect(eq(names, std::vector<std::string>{"bin", "okal", "okal/loader",
                                                                 "bin/a", "TRAILER!!!"}));
                   };
               }};

}  // namespace
