// openkal.stream, openkal.terminal, openkal.conn, openkal.datagram, openkal.event, openkal.secret
// and openkal.timeout.
export module okal.names:streams;
import okal.library;
import okal;
import :entry;
import :time;

namespace okal::names {

// --- openkal.stream

// A stream by its number: a program's own, the end of a pipe, or an open file's.
Ref<Stream> stream_of(Guard& guard, Word number) {
    const Handles& handles = guard.process().handles;
    for (const Handle kind :
         {Handle::stream, Handle::file, Handle::owned_stream, Handle::connection})
        if (Stream* const stream = handles.find<Stream>(kind, number))
            return Ref(stream);
    return {};
}

template <unsigned kWhich>
Word standard(Guard& guard) {
    return guard.process().streams[kWhich];
}

Word read_until(Guard& guard, Word number, Size to, Size size, Size nanoseconds) {
    const Ref<Stream> stream = stream_of(guard, number);
    return stream ? stream->read(guard, to, size, until(nanoseconds)) : -kInvalid;
}
Word read(Guard& guard, Word number, Size to, Size size) {
    return read_until(guard, number, to, size, 0);
}
Word write_until(Guard& guard, Word number, Size from, Size size, Size nanoseconds) {
    const Ref<Stream> stream = stream_of(guard, number);
    return stream ? stream->write(guard, from, size, until(nanoseconds)) : -kInvalid;
}
Word write(Guard& guard, Word number, Size from, Size size) {
    return write_until(guard, number, from, size, 0);
}
int flush(Guard& guard, Word number) {
    const Ref<Stream> stream = stream_of(guard, number);
    return stream ? stream->flush(guard) : kInvalid;
}
Word itself_if_stream(Guard& guard, Word number) {
    return stream_of(guard, number) ? number : 0;
}
Word stream_of_handle(Guard& guard, Word, Word number) {
    return itself_if_stream(guard, number);
}

void close_kind(Guard& guard, Size kind, Word number) {
    Handles& handles = guard.process().handles;
    const auto of = static_cast<Handle>(kind);
    // A program's own streams are not its to close.
    if (kind > static_cast<Size>(Handle::event) || of == Handle::stream ||
        !handles.find(of, number))
        return;
    // What was submitted upon it is cancelled, in every queue there is.
    if (handles.was_submitted(number))
        handles.each<Object>(Handle::event, [&](Object& queue) { queue.released(number); });
    handles.remove(of, number);
}
template <Handle kKind>
void close(Guard& guard, Word number) {
    close_kind(guard, static_cast<Size>(kKind), number);
}

// --- openkal.terminal

Terminal* terminal_of(Guard& guard, Word number) {
    const Ref<Stream> stream = stream_of(guard, number);
    return stream ? stream->terminal() : nullptr;
}

Size stream_properties(Guard& guard, Word number) {
    return terminal_of(guard, number) ? term::interactive : 0;
}
Size terminal_properties(Guard& guard, Word number) {
    const Terminal* const terminal = terminal_of(guard, number);
    if (!terminal)
        return 0;
    return term::has_mode | (terminal->columns() ? term::has_size : 0);
}
int terminal_mode(Guard& guard, Word number, Word out) {
    const Terminal* const terminal = terminal_of(guard, number);
    if (!terminal)
        return kNotSupported;
    return guest::give(out, terminal->mode()) ? kOk : kInvalid;
}
int set_terminal_mode(Guard& guard, Word number, Size mode) {
    Terminal* const terminal = terminal_of(guard, number);
    if (!terminal)
        return kNotSupported;
    terminal->set_mode(mode);
    return kOk;
}
int terminal_size(Guard& guard, Word number, Word columns, Word rows) {
    const Terminal* const terminal = terminal_of(guard, number);
    if (!terminal || !terminal->columns() || !terminal->rows())
        return kNotSupported;
    return guest::give(columns, Size{terminal->columns()}) &&
                   guest::give(rows, Size{terminal->rows()})
               ? kOk
               : kInvalid;
}

// --- openkal.conn and openkal.datagram, which wait so long, or without end

int accept_until(Guard& guard, Word listener, Size nanoseconds, Word out) {
    return connections::accept(guard, listener, out, until(nanoseconds));
}
int accept(Guard& guard, Word listener, Word out) {
    return accept_until(guard, listener, 0, out);
}
int open_until(Guard& guard, Size shape, connections::At place, Size nanoseconds, Word out) {
    return connections::open(guard, shape, place, out, until(nanoseconds));
}
int open(Guard& guard, Size shape, connections::At place, Word out) {
    return open_until(guard, shape, place, 0, out);
}
Word receive_from_until(Guard& guard, Word datagram, Word to, Word size, Word from,
                        Size nanoseconds) {
    return connections::receive_from(guard, datagram, to, size, from, until(nanoseconds));
}
Word receive_from(Guard& guard, Word datagram, Word to, Word size, Word from) {
    return receive_from_until(guard, datagram, to, size, from, 0);
}
int wait_until(Guard& guard, Word process, Size nanoseconds, Word status, Word terminated) {
    return programs::wait(guard, process, status, terminated, until(nanoseconds));
}

// As they were asked for before version 0.27: a stream to an address, or to a name of a directory.
int connect(Guard& guard, Word address, Word out) {
    return connections::open(guard, 0, connections::address_of(address), out, until(0));
}
int connect_at(Guard& guard, files::Name name, Word out) {
    return connections::open(guard, 0, connections::name_of(name), out, until(0));
}
int listen(Guard& guard, Word address, Word out) {
    return connections::listen(guard, 0, connections::address_of(address), out);
}
int listen_at(Guard& guard, files::Name name, Word out) {
    return connections::listen(guard, 0, connections::name_of(name), out);
}
template <Handle kKind, int kWhich>
int endpoint(Guard& guard, Word number, Word out) {
    return connections::endpoint(guard, static_cast<Size>(kKind), number, kWhich, out);
}

// --- openkal.event

int submit_read(Guard& guard, Word queue, Word stream, Word to, Word size, Word tag) {
    return events::read(guard, queue, stream_of(guard, stream), stream, to, size, tag);
}
int submit_write(Guard& guard, Word queue, Word stream, Word from, Word size, Word tag) {
    return events::write(guard, queue, stream_of(guard, stream), stream, from, size, tag);
}

}  // namespace okal::names

export namespace okal::names {

inline constexpr std::array kStream{
    does<close_kind>("kal_close"),
    does<standard<2>, Answer::zero>("kal_stderr"),
    does<standard<0>, Answer::zero>("kal_stdin"),
    does<standard<1>, Answer::zero>("kal_stdout"),
    does<flush>("kal_stream_flush"),
    does<stream_of_handle, Answer::zero>("kal_stream_of"),
    does<stream_properties>("kal_stream_props"),
    does<read>("kal_stream_read"),
    does<write>("kal_stream_write"),
};

inline constexpr std::array kTerminal{
    does<terminal_mode>("kal_terminal_get_mode"),
    does<terminal_properties>("kal_terminal_props"),
    does<set_terminal_mode>("kal_terminal_set_mode"),
    does<terminal_size>("kal_terminal_size"),
};

inline constexpr std::array kTimeout{
    makes<accept_until>("kal_timeout_accept"),
    makes<open_until>("kal_timeout_conn_open"),
    does<port::granularity>("kal_timeout_granularity"),
    does<read_until>("kal_timeout_read"),
    does<receive_from_until>("kal_timeout_recv_from"),
    does<wait_until>("kal_timeout_wait_process"),
    does<write_until>("kal_timeout_write"),
};

inline constexpr std::array kConnection{
    makes<accept>("kal_conn_accept"),
    makes<connections::adopt>("kal_conn_adopt"),
    does<connections::endpoint>("kal_conn_endpoint"),
    does<connections::limits>("kal_conn_limits"),
    makes<connections::listen>("kal_conn_listen"),
    makes<open>("kal_conn_open"),
    makes<connections::pair>("kal_conn_pair"),
    does<connections::receive>("kal_conn_recv"),
    makes<connections::send>("kal_conn_send"),
    does<connections::shutdown>("kal_conn_shutdown"),
    // Until version 0.27.
    makes<accept>("kal_net_accept"),
    does<close<Handle::connection>>("kal_net_close"),
    does<close<Handle::listener>>("kal_net_close_listener"),
    makes<connect>("kal_net_connect"),
    makes<connect_at>("kal_net_connect_at"),
    makes<listen>("kal_net_listen"),
    makes<listen_at>("kal_net_listen_at"),
    does<endpoint<Handle::listener, 1>>("kal_net_listener_local"),
    does<endpoint<Handle::connection, 1>>("kal_net_local"),
    does<endpoint<Handle::connection, 0>>("kal_net_peer"),
    does<connections::shutdown>("kal_net_shutdown"),
    does<itself_if_stream, Answer::zero>("kal_net_stream"),
};

inline constexpr std::array kDatagram{
    does<connections::datagram_local>("kal_datagram_local"),
    makes<connections::open_datagram>("kal_datagram_open"),
    does<receive_from>("kal_datagram_recv_from"),
    makes<connections::send_to>("kal_datagram_send_to"),
    // Until version 0.27.
    does<close<Handle::datagram>>("kal_datagram_close"),
};

inline constexpr std::array kEvent{
    makes<events::accept>("kal_event_accept"), does<events::cancel>("kal_event_cancel"),
    makes<events::exit>("kal_event_exit"),     makes<events::open>("kal_event_open"),
    makes<events::post>("kal_event_post"),     makes<submit_read>("kal_event_read"),
    makes<events::receive>("kal_event_recv"),  makes<events::send>("kal_event_send"),
    does<events::wait>("kal_event_wait"),      makes<events::watch>("kal_event_watch"),
    makes<submit_write>("kal_event_write"),
};

inline constexpr std::array kSecret{
    does<secrets::get>("kal_secret_get"),
    makes<secrets::open>("kal_secret_open"),
    makes<secrets::put>("kal_secret_put"),
    does<secrets::remove>("kal_secret_remove"),
};

}  // namespace okal::names
