// Which of openkal's functions this kernel has for its programs: all, but for those of the features
// it was built without.
export module kernel.names;
import okal.library;
export import okal.names;

namespace kernel {

constexpr bool is_had(std::string_view name) {
    [[maybe_unused]] const auto begins = [&](auto... ways) {
        return (name.starts_with(ways) || ...);
    };
#ifndef MCPP_FEATURE_CONNECTIONS
    if (begins("kal_conn_", "kal_net_", "kal_datagram_") ||
        begins("kal_timeout_accept", "kal_timeout_conn_", "kal_timeout_recv_"))
        return false;
#endif
#ifndef MCPP_FEATURE_COPIES
    if (begins("kal_space_"))
        return false;
#endif
#ifndef MCPP_FEATURE_EVENTS
    if (begins("kal_event_"))
        return false;
#endif
#ifndef MCPP_FEATURE_MAPS
    if (begins("kal_map_"))
        return false;
#endif
#ifndef MCPP_FEATURE_SECRETS
    if (begins("kal_secret_"))
        return false;
#endif
#ifndef MCPP_FEATURE_UNITS
    if (begins("kal_process_job_"))
        return false;
#endif
    return true;
}

}  // namespace kernel

export namespace kernel {

inline constexpr std::span<const okal::names::Name> kNames = okal::names::kChosen<is_had>;

}  // namespace kernel
