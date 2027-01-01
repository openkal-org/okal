// How late a task goes on after the time it waits for, while others ask the kernel for much.
import std;
import mcpplibs.mtest;
import openkal.fs;
import openkal.memory;
import openkal.stream;
import openkal.task;
import openkal.time;
import openkal.types;

using namespace mcpplibs::mtest;

namespace {

kal_dir here() {
    kal_dir directory{};
    kal_fs_preopen(0, &directory, nullptr, 0, nullptr);
    return directory;
}

// Of a thousand times it goes on, in microseconds: the usual one, the tenth latest and the latest.
void measures(std::string_view what, const std::function<void()>& work) {
    std::atomic<bool> is_over = false;
    std::thread other([&] {
        while (!is_over)
            work();
    });
    std::vector<kal_duration> late;
    for (kal_duration next = kal_time_monotonic() + 1'000'000; late.size() < 1000;
         next += 1'000'000) {
        const kal_duration now = kal_time_monotonic();
        if (now < next)
            kal_time_sleep(next - now);
        late.push_back(kal_time_monotonic() - next);
    }
    is_over = true;
    other.join();
    std::ranges::sort(late);
    std::println("  {}: {} us usually, one in a hundred {}, {} us at most", what,
                 late[late.size() / 2] / 1000, late[late.size() * 99 / 100] / 1000,
                 late.back() / 1000);
}

Bench latency{"how late a task goes on", [] {
                  measures("while another computes", [] {
                      for (volatile int turn = 0; turn < 100'000; turn = turn + 1)
                          ;
                  });
                  measures("while another calls", [] { std::this_thread::yield(); });
                  measures("while another takes 16 MiB and gives them back", [] {
                      constexpr std::size_t kRange = 16 << 20;
                      auto* const at = static_cast<volatile char*>(kal_alloc(kRange, 4096));
                      for (std::size_t page = 0; at && page < kRange; page += 4096)
                          at[page] = 1;
                      kal_free(const_cast<char*>(at), kRange, 4096);
                  });
                  measures("while another writes 8 MiB to a file at once", [] {
                      static const std::vector<char> bytes(8 << 20, 'x');
                      constexpr std::string_view kName = "latency.tmp";
                      kal_file file{};
                      if (kal_fs_open(here(), kName.data(), kName.size(),
                                      (kal::fs::open::write | kal::fs::open::create).bits,
                                      &file) != kal_ok)
                          return;
                      kal_fs_write_at(file, bytes.data(), bytes.size(), 0);
                      kal_close({kal::kind::file, file.h});
                      kal_fs_remove(here(), kName.data(), kName.size());
                  });
              }};

Bench claims{"what a task has that claims little", [] {
                 using namespace std::chrono_literals;
                 std::atomic<bool> is_over = false;
                 std::array<std::atomic<std::uint64_t>, 3> turns{};
                 std::vector<std::thread> all;
                 for (const kal_uintptr claim : {0, 1, 2})
                     all.emplace_back([&, claim] {
                         expect(eq(kal_task_set_priority(claim), kal_ok));
                         while (!is_over)
                             ++turns[claim];
                     });
                 std::this_thread::sleep_for(3s);
                 is_over = true;
                 for (std::thread& task : all)
                     task.join();
                 const double whole = static_cast<double>(turns[0] + turns[1] + turns[2]) / 100;
                 std::println("  usual {:.1f} %, low {:.1f} %, background {:.1f} %",
                              turns[0] / whole, turns[1] / whole, turns[2] / whole);
                 expect(gt(turns[0] / whole, 85.0) && gt(turns[1] / whole, 2.0) &&
                        gt(turns[2] / whole, 0.1));
             }};

}  // namespace
