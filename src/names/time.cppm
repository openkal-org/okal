// openkal.time, openkal.random and openkal.prof: what the place is asked for, and no lock is taken.
export module okal.names:time;
import okal.library;
import okal;
import :entry;

namespace okal::names {

// So many nanoseconds, or without end.
Size until(Size nanoseconds) {
    return deadline(nanoseconds ? nanoseconds : kForever);
}

int random(Word out, Size size) {
    std::array<std::byte, 1024> some;
    for (Size done = 0; done < size;) {
        const Size now = std::min<Size>(some.size(), size - done);
        port::random(some.data(), now);
        if (!port::write(as_size(out) + done, some.data(), now))
            return kInvalid;
        done += now;
    }
    return kOk;
}

// Nothing of it is here.
template <auto kAnswer>
auto nothing() {
    return kAnswer;
}

}  // namespace okal::names

export namespace okal::names {

inline constexpr std::array kTime{
    does<port::monotonic>("kal_time_monotonic"),
    does<port::granularity>("kal_time_monotonic_granularity"),
    does<tasks::sleep>("kal_time_sleep"),
    does<port::wall>("kal_time_wall"),
};

inline constexpr std::array kRandom{
    does<random>("kal_random_fill"),
};

// Nothing measures a program here.
inline constexpr std::array kProf{
    does<nothing<Size{0}>>("kal_prof_active"),
    does<nothing<kOk>>("kal_prof_counter"),
    does<nothing<Size{0}>>("kal_prof_mark"),
    does<nothing<kNotSupported>>("kal_prof_sample_begin"),
    does<nothing<kNotSupported>>("kal_prof_sample_end"),
    does<nothing<Size{0}>>("kal_prof_sample_take"),
    does<nothing<kNotSupported>>("kal_prof_touch_begin"),
    does<nothing<kNotSupported>>("kal_prof_touch_end"),
    does<nothing<Size{0}>>("kal_prof_touch_take"),
};

}  // namespace okal::names
