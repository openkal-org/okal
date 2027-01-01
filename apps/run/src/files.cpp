// What the machine gets: the kernel's file and the programs' as they lie in memory, and the
// archive.
module okal.run;
import std;

namespace okal::run {

namespace {

// Numbers in a file are of this machine's order: it is the same processor that runs them.
template <class Value>
std::optional<Value> at(std::string_view file, std::uint64_t where) {
    if (where > file.size() || file.size() - where < sizeof(Value))
        return std::nullopt;
    Value value;
    std::memcpy(&value, file.data() + where, sizeof value);
    return value;
}

// The fields of an ELF file's beginning and of a program header that are read here.
struct Beginning {
    std::uint64_t headers;
    std::uint16_t size, count;
};
std::optional<Beginning> beginning(std::string_view file) {
    const auto headers = at<std::uint64_t>(file, 0x20);
    const auto size = at<std::uint16_t>(file, 0x36), count = at<std::uint16_t>(file, 0x38);
    if (!file.starts_with("\177ELF\2") || !headers || !size || !count)
        return std::nullopt;
    return Beginning{*headers, *size, *count};
}
struct Segment {
    std::uint64_t from, address, size;
};

struct Feature {
    unsigned position;  // of openkal's interface
    std::string_view name;
};
constexpr Feature kFeatures[] = {
    {11, "connections"}, {12, "connections"}, {13, "copies"},
    {15, "maps"},        {19, "secrets"},     {21, "events"},
};

}  // namespace

Result<std::string> read(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    std::string bytes{std::istreambuf_iterator<char>(in), {}};
    if (!in)
        return std::unexpected(std::format("{} cannot be read", file.string()));
    return bytes;
}

Result<void> write(const std::filesystem::path& file, std::string_view bytes) {
    std::ofstream out(file, std::ios::binary);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size())).flush();
    if (!out)
        return std::unexpected(std::format("{} cannot be written", file.string()));
    return {};
}

bool is_linked(std::string_view file) {
    constexpr std::string_view kImage("\0OPENKAL", 8);
    return beginning(file) && !file.substr(8).starts_with(kImage);
}

Result<std::string> as_it_lies(std::string_view file) {
    constexpr std::uint32_t kLoad = 1;
    const std::optional<Beginning> begin = beginning(file);
    std::vector<Segment> segments;
    for (unsigned number = 0; begin && number < begin->count; ++number) {
        const std::uint64_t header = begin->headers + std::uint64_t{number} * begin->size;
        const auto type = at<std::uint32_t>(file, header);
        const auto from = at<std::uint64_t>(file, header + 0x08),
                   address = at<std::uint64_t>(file, header + 0x18),
                   size = at<std::uint64_t>(file, header + 0x20);
        if (!size || (*type == kLoad && (*from > file.size() || file.size() - *from < *size)))
            return std::unexpected("the file is not whole");
        if (*type == kLoad && *size)
            segments.push_back({*from, *address, *size});
    }
    if (segments.empty())
        return std::unexpected("nothing of the file lies in memory");
    const std::uint64_t first = std::ranges::min(segments, {}, &Segment::address).address;
    std::string bytes;
    for (const Segment& segment : segments) {
        constexpr std::uint64_t kMost = std::uint64_t{1} << 30;
        const std::uint64_t where = segment.address - first;
        if (where > kMost || segment.size > kMost)
            return std::unexpected("the file's parts lie too far from one another");
        const std::uint64_t end = where + segment.size;
        if (bytes.size() < end)
            bytes.resize(end);
        file.copy(bytes.data() + where, segment.size, segment.from);
    }
    return bytes;
}

Result<std::vector<std::string_view>> needs(std::string_view image) {
    constexpr std::uint32_t kNote = 4, kVersion = 1;
    constexpr std::string_view kOwner("OPENKAL", 8);
    const std::optional<Beginning> begin = beginning(image);
    if (!begin || is_linked(image))
        return std::unexpected("the file is not an image of openkal");
    for (unsigned number = 0; number < begin->count; ++number) {
        const std::uint64_t header = begin->headers + std::uint64_t{number} * begin->size;
        const auto type = at<std::uint32_t>(image, header);
        const auto from = at<std::uint64_t>(image, header + 0x08),
                   size = at<std::uint64_t>(image, header + 0x20);
        if (!size || *type != kNote || *from > image.size())
            continue;
        // Each note: the sizes of its owner's name and of what it says, its kind, and both.
        for (std::uint64_t note = *from; note - *from < *size;) {
            const auto owner = at<std::uint32_t>(image, note),
                       says = at<std::uint32_t>(image, note + 4),
                       kind = at<std::uint32_t>(image, note + 8);
            if (!kind)
                break;
            const auto whole = [](std::uint64_t bytes) { return (bytes + 3) / 4 * 4; };
            const std::uint64_t words = note + 12 + whole(*owner);
            const auto interfaces = at<std::uint64_t>(image, words + 8);
            if (*kind == kVersion && interfaces && image.substr(note + 12).starts_with(kOwner)) {
                std::vector<std::string_view> names;
                for (const auto& [position, name] : kFeatures)
                    if (*interfaces >> position & 1 && !std::ranges::contains(names, name))
                        names.push_back(name);
                return names;
            }
            note = words + whole(*says);
        }
    }
    return std::unexpected("the image does not say what it needs");
}

std::string archive(std::span<const File> files) {
    constexpr unsigned kDirectory = 0040755, kFile = 0100755;
    std::string all;
    unsigned number = 0;
    const auto add = [&](std::string_view name, unsigned mode, std::string_view bytes) {
        const auto align = [&] { all.resize((all.size() + 3) / 4 * 4); };
        std::format_to(std::back_inserter(all),
                       "070701{:08X}{:08X}{:08X}{:08X}{:08X}{:08X}{:08X}{:08X}{:08X}{:08X}{:08X}"
                       "{:08X}{:08X}",
                       ++number, mode, 0, 0, 1, 0, bytes.size(), 0, 0, 0, 0, name.size() + 1, 0);
        all.append(name).push_back('\0');
        align();
        all.append(bytes);
        align();
    };
    std::set<std::string> directories;
    for (const File& file : files)
        for (auto in = std::filesystem::path(file.path).parent_path(); !in.empty();
             in = in.parent_path())
            directories.insert(in.generic_string());
    for (const std::string& directory : directories)
        add(directory, kDirectory, {});
    for (const File& file : files)
        add(file.path, kFile, file.bytes);
    add("TRAILER!!!", 0, {});
    return all;
}

}  // namespace okal::run
