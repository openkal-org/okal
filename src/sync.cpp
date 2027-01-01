module okal;
import okal.library;
import :port;
import :sync;
import :types;

namespace okal {

namespace {

thread_local bool t_has_it;

}  // namespace

bool Lock::is_mine() {
    return t_has_it;
}

void Lock::acquire(unsigned who, const std::function<void()>& meanwhile) {
    std::atomic_ref<std::uint32_t> held(word_);
    t_has_it = true;  // from here on, as whoever else asks is this worker itself
    std::uint32_t seen = 0;
    if (held.compare_exchange_strong(seen, who))
        return;
    // Whoever waited does not know who else does, so it says that somebody may.
    const std::uint32_t mine = who | kAwaited;
    constexpr Size kLookAgain = 20'000'000;
    for (;;) {
        seen = held.load();
        if (seen == 0 || retired_[seen & ~kAwaited].load()) {
            if (held.compare_exchange_strong(seen, mine))
                return;
            continue;
        }
        if ((seen & kAwaited) == 0 && !held.compare_exchange_strong(seen, seen | kAwaited))
            continue;
        if (meanwhile)
            meanwhile();
        port::hasten(seen & ~kAwaited);
        port::wait(word_, seen | kAwaited, kLookAgain);
    }
}

void Lock::release(unsigned who) {
    std::atomic_ref<std::uint32_t> held(word_);
    t_has_it = false;
    std::uint32_t seen = held.load();
    while ((seen & ~kAwaited) == who) {
        if (!held.compare_exchange_strong(seen, 0))
            continue;
        if (seen & kAwaited) {
            port::wake(word_, 1);
            port::relax();
        }
        return;
    }
}

}  // namespace okal
