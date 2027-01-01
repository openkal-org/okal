// What the kernel's work costs a program, by openkal alone.
import std;
import mcpplibs.mtest;
import mcpplibs.mtest.bench;
import openkal.env;
import openkal.fs;
import openkal.memory;
import openkal.process;
import openkal.stream;
import openkal.time;
import openkal.types;

using namespace mcpplibs::mtest;

namespace {

const child ends{"ends", [](std::vector<std::string>) { return 0; }};

kal_dir here() {
    kal_dir directory{};
    kal_fs_preopen(0, &directory, nullptr, 0, nullptr);
    return directory;
}
constexpr std::string_view kName = "bench.tmp";
constexpr std::size_t kSize = 1 << 20;
kal_file file(kal_uintptr how) {
    kal_file opened{};
    expect(eq(kal_fs_open(here(), kName.data(), kName.size(), how, &opened), kal_ok));
    return opened;
}

Bench call{"a call", [] { bench::measure("call", [] { bench::keep(kal_time_monotonic()); }); }};

Bench memory{"4 MiB are taken, written to in each page, and given back", [] {
                 bench::measure("memory", [] {
                     constexpr std::size_t kRange = 4 << 20;
                     auto* const at = static_cast<volatile char*>(kal_alloc(kRange, 4096));
                     for (std::size_t page = 0; page < kRange; page += 4096)
                         at[page] = 1;
                     kal_free(const_cast<char*>(at), kRange, 4096);
                 });
             }};

Bench files{"a file of 1 MiB is written and read", [] {
                using namespace kal::fs;
                std::vector<char> bytes(kSize, 'x');
                bench::measure("write", [&] {
                    const kal_file to = file((open::write | open::create | open::truncate).bits);
                    kal_fs_write_at(to, bytes.data(), bytes.size(), 0);
                    kal_close({kal::kind::file, to.h});
                });
                bench::measure("read", [&] {
                    const kal_file from = file(open::read.bits);
                    kal_fs_read_at(from, bytes.data(), bytes.size(), 0);
                    kal_close({kal::kind::file, from.h});
                });
                kal_fs_remove(here(), kName.data(), kName.size());
            }};

Bench programs{"a program is started to its end", [] {
                   const std::vector<std::string> all = child_command("ends", {});
                   std::vector<const char*> words;
                   std::vector<kal_uintptr> sizes;
                   for (const std::string& word : all)
                       words.push_back(word.data()), sizes.push_back(word.size());
                   bench::measure("program", [&] {
                       const kal_spawn how{.base = here(), .work = here()};
                       kal_process program{};
                       expect(eq(kal_process_spawn(&how, words[0] + 1, sizes[0] - 1, words.data(),
                                                   sizes.data(), words.size(), nullptr, nullptr, 0,
                                                   nullptr, &program),
                                 kal_ok));
                       int status = 0, terminated = 0;
                       kal_process_wait(program, &status, &terminated);
                       kal_close({kal::kind::process, program.h});
                       expect(eq(status, 0));
                   });
               }};

}  // namespace
