// The files a machine is started with: an archive that its loader brought beside the kernel, as
// Linux has its initial files (cpio, `newc').
export module kernel.archive;
import okal.library;

export namespace kernel {

struct Member {
    std::string_view name;
    unsigned mode;
    std::span<const std::byte> bytes;

    bool is_directory() const {
        return (mode & 0170000) == 0040000;
    }
    bool is_link() const {
        return (mode & 0170000) == 0120000;
    }
    bool is_file() const {
        return (mode & 0170000) == 0100000;
    }
    bool is_executable() const {
        return mode & 0111;
    }
};

// Each member in its order; false where the archive ends before it said so.
bool each_member(std::span<const std::byte> archive,
                 const std::function<void(const Member&)>& with);

}  // namespace kernel
