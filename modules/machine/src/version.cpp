// What openkal asks of every implementation: which version and interfaces there are, and a handle's
// end.
#include <openkal/stream.h>
#include <openkal/time.h>
#include <openkal/version.h>

extern "C" {

kal_u64 kal_version(void) {
    return KAL_VERSION;
}
kal_u64 kal_interfaces(void) {
    return KAL_IFACE_ABORT | KAL_IFACE_STREAM | KAL_IFACE_MEMORY | KAL_IFACE_ENV | KAL_IFACE_TIME |
           KAL_IFACE_TASK;
}
kal_uintptr kal_props(kal_u64 interface) {
    return interface == KAL_IFACE_TIME ? KAL_TIME_PROP_SLEEP_PRECISE : 0;
}

// The three streams there are belong to nobody who could end them.
void kal_close(kal_handle) {}
kal_stream kal_stream_of(kal_handle handle) {
    const bool is_stream = handle.kind == KAL_KIND_STREAM || handle.kind == KAL_KIND_STREAM_OWNED;
    return {is_stream ? handle.h : ~kal_uintptr{0}};
}
}
