// What a program may use on a machine with no system below it.
import std;

namespace {

thread_local int t_turns;

}  // namespace

int main(int count, char** words) {
    using namespace std::chrono;
    std::vector<int> some{3, 1, 2};
    std::ranges::sort(some);
    std::println("a machine with no system: {}, {} words, the last is {}", some, count,
                 words[count - 1]);
    try {
        throw std::runtime_error("caught");
    } catch (const std::exception& error) {
        std::println("{}", error.what());
    }

    // Two threads that wait for each other.
    constexpr int kTurns = 1000;
    std::atomic<int> turn{0};
    int played = 0;
    std::thread other([&] {
        for (; t_turns < kTurns; ++t_turns) {
            turn.wait(0);
            ++played;
            turn = 0;
            turn.notify_one();
        }
    });
    const auto begun = steady_clock::now();
    for (; t_turns < kTurns; ++t_turns) {
        turn = 1;
        turn.notify_one();
        turn.wait(1);
    }
    other.join();
    std::println("{} turns, {} each", played,
                 duration_cast<nanoseconds>(steady_clock::now() - begun) / kTurns);

    const auto before = steady_clock::now();
    std::this_thread::sleep_for(milliseconds(50));
    std::println("slept {}", duration_cast<milliseconds>(steady_clock::now() - before));
    std::println("it is {:%F %R} UTC", floor<seconds>(system_clock::now()));
}
