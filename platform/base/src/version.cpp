// What openkal asks of every implementation: which version and interfaces there are, and a handle's
// end.
module okal.base;
import openkal.random;
import openkal.stream;
import openkal.time;
import openkal.version;

extern "C" {

kal_u64 kal_version(void) {
    return kal::header_version;
}
kal_u64 kal_interfaces(void) {
    using namespace kal::iface;
    return (abort_ | stream | memory | env | time | task | random).bits;
}
kal_uintptr kal_props(kal_u64 interface) {
    if (interface == kal::iface::time.bits)
        return kal::time::sleep_precise.bits;
    return interface == kal::iface::random.bits ? kal::random::hardware.bits : 0;
}

// The three streams there are belong to nobody who could end them.
void kal_close(kal_handle) {}
kal_stream kal_stream_of(kal_handle handle) {
    const bool is_stream =
        handle.kind == kal::kind::stream || handle.kind == kal::kind::stream_owned;
    return {is_stream ? handle.h : ~kal_uintptr{0}};
}
}
