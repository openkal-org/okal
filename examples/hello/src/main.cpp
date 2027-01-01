import std;

int main() {
    std::vector<int> some{3, 1, 2};
    std::ranges::sort(some);
    std::println("hello from a machine with no system: {}", some);
    try {
        throw std::runtime_error("caught");
    } catch (const std::exception& error) {
        std::println("{}", error.what());
    }
    return 7;
}
