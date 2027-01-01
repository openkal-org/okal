// A machine that lasts as long as one program: the kernel, the files it begins with, and the
// program's words.
export module okal.run;
import std;

export namespace okal::run {

template <class Value>
using Result = std::expected<Value, std::string>;

Result<std::string> read(const std::filesystem::path& file);
Result<void> write(const std::filesystem::path& file, std::string_view bytes);

// Whether a file is an executable of a linker that lies in memory as its program headers say; an
// image of openkal is not, for it is put there by a loader.
bool is_linked(std::string_view file);
// Such a file's bytes, as they lie in memory from its first address on.
Result<std::string> as_it_lies(std::string_view file);

// The features of okal's kernel that an image of openkal cannot do without, by their names.
Result<std::vector<std::string_view>> needs(std::string_view image);

struct File {
    std::string path;  // without a `/' before it
    std::string bytes;
};
// The files as a boot loader brings them: cpio's "newc", with the directories they are in.
std::string archive(std::span<const File> files);

struct Machine {
    // Where the virtual machine's programs are: okrun, mvm.oke and openhal-cpu.
    std::filesystem::path programs;
    // As it lies in memory.
    std::string kernel;
    std::vector<File> files;
    std::string memory = "512M";
    // So long the machine may run; without end if it is zero.
    std::chrono::milliseconds most{0};
};
struct End {
    int status = 0;
    std::string written;
};

// The directory of the virtual machine as xlings installs it, the newest there is.
Result<std::filesystem::path> installed();
// Runs the program that the first word names. What it writes is given to `heard' as it comes.
Result<End> run(const Machine& machine, std::span<const std::string> words,
                const std::function<void(std::string_view)>& heard = {});

}  // namespace okal::run
