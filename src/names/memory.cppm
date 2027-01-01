// openkal.memory, openkal.region and openkal.exec.
export module okal.names:memory;
import okal.library;
import okal;
import :entry;
import :time;

namespace okal::names {

Word allocate_executable(Guard& guard, Word size) {
    return exec::allocate(guard, 0, size);
}
Word allocate_executable_at(Guard& guard, Word at, Word size) {
    return at ? exec::allocate(guard, at, size) : 0;
}
int publish(Guard& guard, Word region, Size size) {
    const Size pages = (size + exec::kGranularity - 1) / exec::kGranularity;
    return exec::publish(guard, region, 0, pages * exec::kGranularity);
}

}  // namespace okal::names

export namespace okal::names {

inline constexpr std::array kMemory{
    makes<memory::allocate, Answer::zero>("kal_alloc"),
    does<memory::release>("kal_free"),
    does<nothing<memory::kGranularity>>("kal_memory_granularity"),
    does<memory::info>("kal_memory_info"),
};

inline constexpr std::array kRegion{
    makes<memory::commit>("kal_region_commit"),
    does<memory::decommit>("kal_region_decommit"),
    does<memory::discard>("kal_region_discard"),
    does<memory::release>("kal_region_release"),
    makes<memory::reserve, Answer::zero>("kal_region_reserve"),
};

inline constexpr std::array kExecutable{
    makes<allocate_executable, Answer::zero>("kal_exec_alloc"),
    makes<allocate_executable_at, Answer::zero>("kal_exec_alloc_at"),
    does<exec::release>("kal_exec_free"),
    does<nothing<exec::kGranularity>>("kal_exec_granularity"),
    does<exec::map>("kal_exec_map_part"),
    does<publish>("kal_exec_publish"),
    does<exec::publish>("kal_exec_publish_part"),
    does<exec::seal>("kal_exec_seal_part"),
};

}  // namespace okal::names
