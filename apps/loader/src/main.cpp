// Runs the image its program was started from. The kernel puts this into the program's memory and
// begins it there; it reads the image, puts that beside itself, and goes on as the program.
#include <okrun.h>
#include <openkal/env.h>
#include <openkal/fs.h>
#include <openkal/map.h>
#include <openkal/stream.h>

// The kernel's: the file the program is started from, which may have no name in what it was given.
extern "C" int okal_image(struct kal_file* out);

namespace {

void say(const char* text) {
    kal_uintptr size = 0;
    while (text[size])
        ++size;
    kal_stream_write(kal_stderr(), text, size);
}

// The file's bytes; null where it has none, or there is no memory.
const void* bytes_of(kal_file file, kal_uintptr& size) {
    kal_node_info told{};
    told.self_size = sizeof told;
    void* at = nullptr;
    if (kal_fs_file_info(file, KAL_INFO_SIZE, &told) != kal_ok || !told.size ||
        kal_map_file(file, 0, told.size, 0, &at) != kal_ok)
        return nullptr;
    size = told.size;
    return at;
}

}  // namespace

int main(int count, char** words) {
    constexpr int kNotStarted = 127;
    static char name[4096];
    char why[512] = "it has no file";
    const kal_intptr length = kal_env_image(name, sizeof name - 1);
    // Whatever this program starts, the kernel starts: no loader is asked to, so none has this
    // name.
    okrun_options options{};
    options.loader = "/okal/loader";
    kal_file file{};
    if (length > 0 && length < static_cast<kal_intptr>(sizeof name) && !okal_image(&file)) {
        const char* const* const own = const_cast<const char* const*>(words);
        // By its name the runner reads of it what it needs, as it needs it.
        kal_uintptr size = 0;
        okrun_run_file(name, count, own, &options, why, sizeof why);
        if (const void* const bytes = bytes_of(file, size))
            okrun_run_bytes(bytes, size, name, count, own, &options, why, sizeof why);
    }
    say(name);
    say(": ");
    say(why);
    say("\n");
    return kNotStarted;
}
