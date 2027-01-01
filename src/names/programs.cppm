// openkal.abort, openkal.env, openkal.process, openkal.task and openkal.space, and what a loader
// gives its image.
export module okal.names:programs;
import okal.library;
import okal;
import :entry;
import :streams;
import :time;

namespace okal::names {

// --- openkal.abort

void abort(Guard& guard, Size message, Size length) {
    constexpr Size kLongest = 65536;
    if (const Ref<Stream> errors = stream_of(guard, guard.process().streams[2]))
        errors->write(guard, message, std::min(length, kLongest), deadline(0));
    end_process(guard.process(), cause::aborted, kByAnother);
}
void exit(Guard& guard, int status) {
    end_process(guard.process(), status, kByItself);
}

// --- openkal.env

Size argument_count(Guard& guard) {
    return guard.process().arguments.size();
}
Word argument(Guard& guard, Size index, Word out, Word room) {
    const std::vector<std::string>& all = guard.process().arguments;
    return index < all.size() ? guest::copy(all[static_cast<std::size_t>(index)], out, room)
                              : -kNotFound;
}
Size variable_count(Guard& guard) {
    return guard.process().variables.size();
}
Word variable_name(Guard& guard, Size index, Word out, Word room) {
    const auto& all = guard.process().variables;
    return index < all.size() ? guest::copy(all[static_cast<std::size_t>(index)].first, out, room)
                              : -kNotFound;
}
Word variable(Guard& guard, Word name, Word length, Word out, Word room) {
    const std::optional<std::string> asked = guest::text(name, length, Size{1} << 16);
    if (!asked)
        return -kInvalid;
    for (const auto& [called, value] : guard.process().variables)
        if (called == *asked)
            return guest::copy(value, out, room);
    return -kNotFound;
}
Word image(Guard& guard, Word out, Word room) {
    const std::string& path = guard.process().image;
    return path.empty() ? -kNotFound : guest::copy(path, out, room);
}
Word system(Guard& guard, Word out, Word room) {
    return guest::copy(guard.process().system, out, room);
}
int resources(Guard& guard) {
    return programs::preference(guard.process());
}

// --- openkal.process

int wait(Guard& guard, Word process, Word status, Word terminated) {
    return programs::wait(guard, process, status, terminated, kForever);
}

// --- openkal.task

int start_task(Guard& guard, Word entry, Word argument, Word out) {
    return tasks::start(guard, entry, argument, 0, out);
}
// The place's workers have a scheduler of their own; a program that is over leaves here.
void yield(Guard&) {}
Size current_task() {
    return running()->identity;
}
int set_priority(Size priority) {
    constexpr Size kBackground = 2;
    if (priority > kBackground)
        return kInvalid;
    if (priority >= port::claims())
        return kNotSupported;
    port::claim(static_cast<unsigned>(priority));
    return kOk;
}

// --- a loader's

void leave(int status, Stack caller) {
    loader::exit(status, port::beneath(caller.at));
}
int each_image(Word callback, Word context, Stack caller) {
    return loader::each(callback, context, port::beneath(caller.at));
}
Size image_at(Guard& guard, Size address) {
    const Process& process = guard.process();
    return address >= process.base && address < process.end ? process.base : 0;
}
Size base_of(Guard& guard, Size image) {
    return image ? image : Size{guard.process().base};
}

// The file the program is started from, which it may not find under its name: to read, once.
int open_image(Guard& guard, Word out) {
    Process& process = guard.process();
    const Ref<Object> file = std::exchange(process.image_file, {});
    if (!file)
        return kNotFound;
    const Word handle =
        process.handles.add(Handle::file, made<OpenFile>(file.as<File>(), open::read));
    return guest::give(out, handle) ? kOk : kInvalid;
}

}  // namespace okal::names

export namespace okal::names {

inline constexpr std::array kAbort{
    does<abort>("kal_abort"),
    does<exit>("kal_exit"),
};

inline constexpr std::array kEnvironment{
    does<argument>("kal_env_arg"),
    does<argument_count>("kal_env_arg_count"),
    does<image>("kal_env_image"),
    does<nothing<Word{-kNotFound}>>("kal_env_loader"),
    does<resources>("kal_env_resources"),
    does<system>("kal_env_system"),
    does<variable>("kal_env_var"),
    does<variable_name>("kal_env_var_at"),
    does<variable_count>("kal_env_var_count"),
};

inline constexpr std::array kProcess{
    does<programs::end_as_requested>("kal_process_end_as_requested"),
    does<programs::info>("kal_process_info"),
    makes<programs::create_unit>("kal_process_job_create"),
    does<programs::enter_unit>("kal_process_job_enter"),
    does<programs::foreground>("kal_process_job_foreground"),
    does<programs::limit_unit>("kal_process_job_limit"),
    does<programs::members_of_unit>("kal_process_job_members"),
    does<programs::observe_unit>("kal_process_job_observe"),
    makes<programs::open_unit>("kal_process_job_open"),
    does<nothing<kNotSupported>>("kal_process_job_pause"),
    does<programs::reference_of_unit>("kal_process_job_reference"),
    does<nothing<kNotSupported>>("kal_process_job_resume"),
    does<programs::retire_unit>("kal_process_job_retire"),
    does<programs::terminate_unit>("kal_process_job_terminate"),
    does<programs::use_of_unit>("kal_process_job_usage"),
    does<programs::limits>("kal_process_limits"),
    does<programs::name>("kal_process_name"),
    makes<programs::open_id>("kal_process_open_id"),
    makes<programs::pipe>("kal_process_pipe"),
    makes<programs::itself>("kal_process_self"),
    makes<programs::spawn>("kal_process_spawn"),
    does<programs::stop_requested, Answer::zero>("kal_process_stop_requested"),
    does<programs::terminate>("kal_process_terminate"),
    does<wait>("kal_process_wait"),
    // Until version 0.27.
    makes<programs::pipe>("kal_process_channel"),
    does<close<Handle::owned_stream>>("kal_process_channel_close"),
    does<close<Handle::process>>("kal_process_close"),
    does<close<Handle::job>>("kal_process_job_close"),
};

inline constexpr std::array kTask{
    does<port::cores>("kal_task_cores"),
    does<current_task>("kal_task_current"),
    does<tasks::join>("kal_task_join"),
    does<port::parallelism>("kal_task_parallelism"),
    does<set_priority>("kal_task_set_priority"),
    does<tasks::stack>("kal_task_stack"),
    makes<start_task>("kal_task_start"),
    makes<tasks::start>("kal_task_start_sized"),
    does<tasks::wait>("kal_task_wait"),
    does<tasks::wake>("kal_task_wake"),
    does<yield>("kal_task_yield"),
};

inline constexpr std::array kSpace{
    makes<programs::start_copy>("kal_space_start"),
};

// What a loader gives an image (oki.h), and what openkal-image's asks of this one.
inline constexpr std::array kLoader{
    does<open_image>("okal_image"),   does<loader::at_end>("oki_at_end"),
    does<base_of>("oki_base"),        does<nothing<Size{0}>>("oki_close"),
    does<image_at>("oki_containing"), does<each_image>("oki_each"),
    does<leave>("oki_exit"),          does<nothing<Size{0}>>("oki_hold"),
};

}  // namespace okal::names
