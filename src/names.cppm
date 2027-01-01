// openkal's functions as a program calls them, over the kernel.
//
// A kernel has all of them, or those that are chosen. What is left out is refused by its name, and
// its code is not in the kernel, with all that only it used.
export module okal.names;
import okal.library;
import okal;
export import :entry;
export import :files;
export import :memory;
export import :programs;
export import :streams;
export import :time;

namespace okal::names {

// openkal's interfaces with the names of each, and last what is no interface of its.
struct Interface {
    Size position;
    std::span<const Offer> names;
};
inline constexpr Interface kInterfaces[] = {
    {interface::abort, kAbort},
    {interface::stream, kStream},
    {interface::memory, kMemory},
    {interface::env, kEnvironment},
    {interface::time, kTime},
    {interface::random, kRandom},
    {interface::files, kFiles},
    {interface::process, kProcess},
    {interface::task, kTask},
    {interface::executable, kExecutable},
    {interface::terminal, kTerminal},
    {interface::connection, kConnection},
    {interface::datagram, kDatagram},
    {interface::space, kSpace},
    {interface::timeout, kTimeout},
    {interface::map, kMap},
    {interface::region, kRegion},
    {interface::prof, kProf},
    {interface::secret, kSecret},
    {interface::event, kEvent},
    {0, kLoader},
};

using Choice = bool (*)(std::string_view name);

// The interfaces a function is chosen of.
template <Choice kIsChosen>
consteval Size chosen() {
    Size all = 0;
    for (const Interface& one : kInterfaces)
        if (std::ranges::any_of(one.names, [](const Name& name) { return kIsChosen(name.name); }))
            all |= one.position;
    return all;
}

// Properties that are there where a function is.
struct Property {
    Size of;
    Size positions;
    std::string_view name;
};
inline constexpr Property kProperties[] = {
    {interface::process, at(6), "kal_process_job_create"},
    {interface::process, at(10), "kal_process_job_usage"},
    {interface::process, at(11), "kal_process_job_limit"},
    {interface::process, at(15), "kal_process_job_observe"},
    {interface::process, at(17), "kal_process_job_foreground"},
    {interface::process, at(23), "kal_process_job_members"},
    {interface::event, at(1) | at(5), "kal_conn_open"},
};
template <Choice kIsChosen>
consteval Size lacking(Size of) {
    Size all = 0;
    for (const Property& one : kProperties)
        if (one.of == of && !kIsChosen(one.name))
            all |= one.positions;
    return all;
}

// --- what a program asks before anything else

Size version() {
    return kVersion;
}
// Memory to execute is an interface only where there is some.
template <Choice kIsChosen>
Size interfaces() {
    constexpr Size kThere = chosen<kIsChosen>();
    if constexpr (kThere & interface::executable)
        return exec::properties() ? kThere : kThere & ~interface::executable;
    else
        return kThere;
}
template <Choice kIsChosen>
Size properties(Size of) {
    if (!(interfaces<kIsChosen>() & of))
        return 0;
    switch (of) {
        case interface::executable:
            return exec::properties();
        case interface::task:
            return interface::task_properties | (port::claims() > 1 ? interface::priorities : 0);
        case interface::time:
            return interface::time_properties;
        case interface::process:
            return interface::process_properties & ~lacking<kIsChosen>(interface::process);
        case interface::connection:
            return interface::connection_properties;
        case interface::datagram:
            return interface::datagram_properties;
        case interface::event:
            return interface::event_properties & ~lacking<kIsChosen>(interface::event);
        case interface::space:
            return interface::space_properties;
        case interface::region:
            return interface::region_properties;
        default:
            return 0;
    }
}
template <Choice kIsChosen, Size kOf>
Size properties_of() {
    return properties<kIsChosen>(kOf);
}
template <Choice kIsChosen>
inline constexpr std::array kAsking{
    does<version>("kal_version"),
    does<interfaces<kIsChosen>>("kal_interfaces"),
    does<properties<kIsChosen>>("kal_props"),
    // Until version 0.27.
    does<properties_of<kIsChosen, interface::datagram>>("kal_datagram_props"),
    does<properties_of<kIsChosen, interface::connection>>("kal_net_props"),
    does<properties_of<kIsChosen, interface::process>>("kal_process_props"),
    does<properties_of<kIsChosen, interface::random>>("kal_random_props"),
    does<properties_of<kIsChosen, interface::region>>("kal_region_props"),
    does<properties_of<kIsChosen, interface::task>>("kal_task_props"),
    does<properties_of<kIsChosen, interface::time>>("kal_time_props"),
};

template <Choice kIsChosen>
consteval auto choose() {
    constexpr std::size_t kCount = [] {
        std::size_t all = kAsking<kIsChosen>.size();
        for (const Interface& one : kInterfaces)
            all += one.names.size();
        return all;
    }();
    std::array<Name, kCount> all{};
    auto next = std::ranges::copy(kAsking<kIsChosen>, all.begin()).out;
    for (const Interface& one : kInterfaces)
        for (const Offer& offer : one.names)
            *next++ = {offer.name, kIsChosen(offer.name) ? offer.function : offer.without};
    std::ranges::sort(all, {}, [](const Name& one) { return std::string_view(one.name); });
    return all;
}

}  // namespace okal::names

export namespace okal::names {

// In the order of their names: what a program is told of them is so.
template <bool (*kIsChosen)(std::string_view name)>
inline constexpr auto kChosen = choose<kIsChosen>();

constexpr bool is_any(std::string_view) {
    return true;
}
inline constexpr std::span<const Name> kAll = kChosen<is_any>;

}  // namespace okal::names
