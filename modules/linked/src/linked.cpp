// The C names of openkal for the program that is linked with this.
module okal.linked;
import std;
import okal;
import okal.names;

using okal::Word;

extern "C" {

Word program_kal_version(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_interfaces(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_props(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_abort(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_exit(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_stdin(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_stdout(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_stderr(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_stream_read(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_stream_write(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_stream_flush(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_stream_props(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_stream_of(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_close(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_alloc(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_free(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_memory_granularity(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_memory_info(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_region_reserve(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_region_commit(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_region_decommit(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_region_discard(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_region_release(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_env_arg_count(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_env_arg(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_env_var(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_env_var_count(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_env_var_at(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_env_image(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_env_loader(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_env_system(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_env_resources(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_time_monotonic(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_time_wall(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_time_monotonic_granularity(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_time_sleep(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_random_fill(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_terminal_get_mode(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_terminal_set_mode(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_terminal_size(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_terminal_props(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_timeout_read(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_timeout_write(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_timeout_granularity(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_timeout_accept(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_timeout_conn_open(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_timeout_recv_from(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_timeout_wait_process(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_task_start(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_task_start_sized(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_task_join(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_task_yield(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_task_current(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_task_stack(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_task_parallelism(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_task_cores(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_task_set_priority(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_task_wait(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_task_wake(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_pipe(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_wait(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_terminate(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_stop_requested(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_end_as_requested(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_self(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_open_id(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_info(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_name(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_limits(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_job_enter(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_job_terminate(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_job_foreground(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_job_create(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_job_open(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_job_observe(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_job_retire(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_job_usage(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_job_limit(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_job_members(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_job_reference(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_job_pause(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_job_resume(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_space_start(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_secret_open(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_secret_put(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_secret_get(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_secret_remove(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_conn_pair(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_conn_listen(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_conn_accept(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_conn_open(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_conn_adopt(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_conn_send(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_conn_recv(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_conn_shutdown(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_conn_endpoint(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_conn_limits(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_datagram_open(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_datagram_local(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_datagram_send_to(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_datagram_recv_from(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_event_open(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_event_read(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_event_write(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_event_recv(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_event_send(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_event_accept(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_event_exit(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_event_watch(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_event_post(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_event_cancel(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_event_wait(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_preopen_count(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_preopen(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_props(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_max_name(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_open_dir(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_open(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_seek(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_truncate(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_read_at(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_write_at(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_info(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_file_info(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_set_modified(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_set_modified_at(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_set_executable_at(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_set_writable_at(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_mkdir(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_remove(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_rename(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_rename_flags(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_link_create(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_link_read(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_hard_link(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_resolved_name(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_lock(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_unlock(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_capacity(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_flush_dir(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_list_begin(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_list_next(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_list_next_info(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_dir_attenuate(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_dir_apart(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_apart_begin(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_apart_next(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_map_file(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_map_sync(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_map_release(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_prof_active(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_prof_counter(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_prof_mark(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_prof_sample_begin(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_prof_sample_take(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_prof_sample_end(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_prof_touch_begin(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_prof_touch_take(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_prof_touch_end(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_time_props(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_random_props(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_task_props(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_region_props(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_close_dir(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_close_file(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_fs_stream(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_props(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_channel(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_channel_close(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_close(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_process_job_close(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_net_props(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_net_connect(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_net_connect_at(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_net_listen(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_net_listen_at(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_net_accept(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_net_shutdown(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_net_peer(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_net_local(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_net_listener_local(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_net_stream(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_net_close(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_net_close_listener(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_datagram_close(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_kal_datagram_props(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_oki_at_end(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_oki_exit(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_oki_each(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_oki_containing(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_oki_base(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_oki_hold(Word, Word, Word, Word, Word, Word, Word, Word, Word);
Word program_oki_close(Word, Word, Word, Word, Word, Word, Word, Word, Word);

Word kal_version(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_version(a, b, c, d, e, f, g, h, i);
}
Word kal_interfaces(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_interfaces(a, b, c, d, e, f, g, h, i);
}
Word kal_props(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_props(a, b, c, d, e, f, g, h, i);
}
Word kal_abort(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_abort(a, b, c, d, e, f, g, h, i);
}
Word kal_exit(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_exit(a, b, c, d, e, f, g, h, i);
}
Word kal_stdin(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_stdin(a, b, c, d, e, f, g, h, i);
}
Word kal_stdout(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_stdout(a, b, c, d, e, f, g, h, i);
}
Word kal_stderr(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_stderr(a, b, c, d, e, f, g, h, i);
}
Word kal_stream_read(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_stream_read(a, b, c, d, e, f, g, h, i);
}
Word kal_stream_write(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_stream_write(a, b, c, d, e, f, g, h, i);
}
Word kal_stream_flush(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_stream_flush(a, b, c, d, e, f, g, h, i);
}
Word kal_stream_props(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_stream_props(a, b, c, d, e, f, g, h, i);
}
Word kal_stream_of(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_stream_of(a, b, c, d, e, f, g, h, i);
}
Word kal_close(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_close(a, b, c, d, e, f, g, h, i);
}
Word kal_alloc(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_alloc(a, b, c, d, e, f, g, h, i);
}
Word kal_free(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_free(a, b, c, d, e, f, g, h, i);
}
Word kal_memory_granularity(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                            Word i) {
    return program_kal_memory_granularity(a, b, c, d, e, f, g, h, i);
}
Word kal_memory_info(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_memory_info(a, b, c, d, e, f, g, h, i);
}
Word kal_region_reserve(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_region_reserve(a, b, c, d, e, f, g, h, i);
}
Word kal_region_commit(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_region_commit(a, b, c, d, e, f, g, h, i);
}
Word kal_region_decommit(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_region_decommit(a, b, c, d, e, f, g, h, i);
}
Word kal_region_discard(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_region_discard(a, b, c, d, e, f, g, h, i);
}
Word kal_region_release(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_region_release(a, b, c, d, e, f, g, h, i);
}
Word kal_env_arg_count(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_env_arg_count(a, b, c, d, e, f, g, h, i);
}
Word kal_env_arg(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_env_arg(a, b, c, d, e, f, g, h, i);
}
Word kal_env_var(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_env_var(a, b, c, d, e, f, g, h, i);
}
Word kal_env_var_count(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_env_var_count(a, b, c, d, e, f, g, h, i);
}
Word kal_env_var_at(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_env_var_at(a, b, c, d, e, f, g, h, i);
}
Word kal_env_image(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_env_image(a, b, c, d, e, f, g, h, i);
}
Word kal_env_loader(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_env_loader(a, b, c, d, e, f, g, h, i);
}
Word kal_env_system(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_env_system(a, b, c, d, e, f, g, h, i);
}
Word kal_env_resources(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_env_resources(a, b, c, d, e, f, g, h, i);
}
Word kal_time_monotonic(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_time_monotonic(a, b, c, d, e, f, g, h, i);
}
Word kal_time_wall(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_time_wall(a, b, c, d, e, f, g, h, i);
}
Word kal_time_monotonic_granularity(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                                    Word i) {
    return program_kal_time_monotonic_granularity(a, b, c, d, e, f, g, h, i);
}
Word kal_time_sleep(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_time_sleep(a, b, c, d, e, f, g, h, i);
}
Word kal_random_fill(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_random_fill(a, b, c, d, e, f, g, h, i);
}
Word kal_terminal_get_mode(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_terminal_get_mode(a, b, c, d, e, f, g, h, i);
}
Word kal_terminal_set_mode(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_terminal_set_mode(a, b, c, d, e, f, g, h, i);
}
Word kal_terminal_size(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_terminal_size(a, b, c, d, e, f, g, h, i);
}
Word kal_terminal_props(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_terminal_props(a, b, c, d, e, f, g, h, i);
}
Word kal_timeout_read(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_timeout_read(a, b, c, d, e, f, g, h, i);
}
Word kal_timeout_write(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_timeout_write(a, b, c, d, e, f, g, h, i);
}
Word kal_timeout_granularity(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                             Word i) {
    return program_kal_timeout_granularity(a, b, c, d, e, f, g, h, i);
}
Word kal_timeout_accept(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_timeout_accept(a, b, c, d, e, f, g, h, i);
}
Word kal_timeout_conn_open(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_timeout_conn_open(a, b, c, d, e, f, g, h, i);
}
Word kal_timeout_recv_from(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_timeout_recv_from(a, b, c, d, e, f, g, h, i);
}
Word kal_timeout_wait_process(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                              Word i) {
    return program_kal_timeout_wait_process(a, b, c, d, e, f, g, h, i);
}
Word kal_task_start(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_task_start(a, b, c, d, e, f, g, h, i);
}
Word kal_task_start_sized(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_task_start_sized(a, b, c, d, e, f, g, h, i);
}
Word kal_task_join(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_task_join(a, b, c, d, e, f, g, h, i);
}
Word kal_task_yield(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_task_yield(a, b, c, d, e, f, g, h, i);
}
Word kal_task_current(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_task_current(a, b, c, d, e, f, g, h, i);
}
Word kal_task_stack(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_task_stack(a, b, c, d, e, f, g, h, i);
}
Word kal_task_parallelism(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_task_parallelism(a, b, c, d, e, f, g, h, i);
}
Word kal_task_cores(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_task_cores(a, b, c, d, e, f, g, h, i);
}
Word kal_task_set_priority(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_task_set_priority(a, b, c, d, e, f, g, h, i);
}
Word kal_task_wait(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_task_wait(a, b, c, d, e, f, g, h, i);
}
Word kal_task_wake(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_task_wake(a, b, c, d, e, f, g, h, i);
}
Word kal_process_pipe(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_pipe(a, b, c, d, e, f, g, h, i);
}
Word kal_process_wait(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_wait(a, b, c, d, e, f, g, h, i);
}
Word kal_process_terminate(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_terminate(a, b, c, d, e, f, g, h, i);
}
Word kal_process_stop_requested(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                                Word i) {
    return program_kal_process_stop_requested(a, b, c, d, e, f, g, h, i);
}
Word kal_process_end_as_requested(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                                  Word i) {
    return program_kal_process_end_as_requested(a, b, c, d, e, f, g, h, i);
}
Word kal_process_self(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_self(a, b, c, d, e, f, g, h, i);
}
Word kal_process_open_id(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_open_id(a, b, c, d, e, f, g, h, i);
}
Word kal_process_info(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_info(a, b, c, d, e, f, g, h, i);
}
Word kal_process_name(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_name(a, b, c, d, e, f, g, h, i);
}
Word kal_process_limits(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_limits(a, b, c, d, e, f, g, h, i);
}
Word kal_process_job_enter(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_job_enter(a, b, c, d, e, f, g, h, i);
}
Word kal_process_job_terminate(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                               Word i) {
    return program_kal_process_job_terminate(a, b, c, d, e, f, g, h, i);
}
Word kal_process_job_foreground(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                                Word i) {
    return program_kal_process_job_foreground(a, b, c, d, e, f, g, h, i);
}
Word kal_process_job_create(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                            Word i) {
    return program_kal_process_job_create(a, b, c, d, e, f, g, h, i);
}
Word kal_process_job_open(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_job_open(a, b, c, d, e, f, g, h, i);
}
Word kal_process_job_observe(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                             Word i) {
    return program_kal_process_job_observe(a, b, c, d, e, f, g, h, i);
}
Word kal_process_job_retire(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                            Word i) {
    return program_kal_process_job_retire(a, b, c, d, e, f, g, h, i);
}
Word kal_process_job_usage(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_job_usage(a, b, c, d, e, f, g, h, i);
}
Word kal_process_job_limit(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_job_limit(a, b, c, d, e, f, g, h, i);
}
Word kal_process_job_members(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                             Word i) {
    return program_kal_process_job_members(a, b, c, d, e, f, g, h, i);
}
Word kal_process_job_reference(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                               Word i) {
    return program_kal_process_job_reference(a, b, c, d, e, f, g, h, i);
}
Word kal_process_job_pause(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_job_pause(a, b, c, d, e, f, g, h, i);
}
Word kal_process_job_resume(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                            Word i) {
    return program_kal_process_job_resume(a, b, c, d, e, f, g, h, i);
}
Word kal_space_start(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_space_start(a, b, c, d, e, f, g, h, i);
}
Word kal_secret_open(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_secret_open(a, b, c, d, e, f, g, h, i);
}
Word kal_secret_put(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_secret_put(a, b, c, d, e, f, g, h, i);
}
Word kal_secret_get(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_secret_get(a, b, c, d, e, f, g, h, i);
}
Word kal_secret_remove(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_secret_remove(a, b, c, d, e, f, g, h, i);
}
Word kal_conn_pair(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_conn_pair(a, b, c, d, e, f, g, h, i);
}
Word kal_conn_listen(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_conn_listen(a, b, c, d, e, f, g, h, i);
}
Word kal_conn_accept(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_conn_accept(a, b, c, d, e, f, g, h, i);
}
Word kal_conn_open(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_conn_open(a, b, c, d, e, f, g, h, i);
}
Word kal_conn_adopt(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_conn_adopt(a, b, c, d, e, f, g, h, i);
}
Word kal_conn_send(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_conn_send(a, b, c, d, e, f, g, h, i);
}
Word kal_conn_recv(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_conn_recv(a, b, c, d, e, f, g, h, i);
}
Word kal_conn_shutdown(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_conn_shutdown(a, b, c, d, e, f, g, h, i);
}
Word kal_conn_endpoint(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_conn_endpoint(a, b, c, d, e, f, g, h, i);
}
Word kal_conn_limits(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_conn_limits(a, b, c, d, e, f, g, h, i);
}
Word kal_datagram_open(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_datagram_open(a, b, c, d, e, f, g, h, i);
}
Word kal_datagram_local(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_datagram_local(a, b, c, d, e, f, g, h, i);
}
Word kal_datagram_send_to(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_datagram_send_to(a, b, c, d, e, f, g, h, i);
}
Word kal_datagram_recv_from(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                            Word i) {
    return program_kal_datagram_recv_from(a, b, c, d, e, f, g, h, i);
}
Word kal_event_open(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_event_open(a, b, c, d, e, f, g, h, i);
}
Word kal_event_read(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_event_read(a, b, c, d, e, f, g, h, i);
}
Word kal_event_write(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_event_write(a, b, c, d, e, f, g, h, i);
}
Word kal_event_recv(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_event_recv(a, b, c, d, e, f, g, h, i);
}
Word kal_event_send(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_event_send(a, b, c, d, e, f, g, h, i);
}
Word kal_event_accept(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_event_accept(a, b, c, d, e, f, g, h, i);
}
Word kal_event_exit(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_event_exit(a, b, c, d, e, f, g, h, i);
}
Word kal_event_watch(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_event_watch(a, b, c, d, e, f, g, h, i);
}
Word kal_event_post(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_event_post(a, b, c, d, e, f, g, h, i);
}
Word kal_event_cancel(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_event_cancel(a, b, c, d, e, f, g, h, i);
}
Word kal_event_wait(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_event_wait(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_preopen_count(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_preopen_count(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_preopen(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_preopen(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_props(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_props(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_max_name(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_max_name(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_open_dir(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_open_dir(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_open(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_open(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_seek(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_seek(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_truncate(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_truncate(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_read_at(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_read_at(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_write_at(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_write_at(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_info(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_info(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_file_info(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_file_info(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_set_modified(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_set_modified(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_set_modified_at(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                            Word i) {
    return program_kal_fs_set_modified_at(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_set_executable_at(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                              Word i) {
    return program_kal_fs_set_executable_at(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_set_writable_at(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                            Word i) {
    return program_kal_fs_set_writable_at(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_mkdir(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_mkdir(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_remove(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_remove(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_rename(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_rename(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_rename_flags(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_rename_flags(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_link_create(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_link_create(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_link_read(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_link_read(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_hard_link(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_hard_link(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_resolved_name(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_resolved_name(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_lock(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_lock(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_unlock(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_unlock(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_capacity(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_capacity(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_flush_dir(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_flush_dir(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_list_begin(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_list_begin(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_list_next(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_list_next(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_list_next_info(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_list_next_info(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_dir_attenuate(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_dir_attenuate(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_dir_apart(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_dir_apart(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_apart_begin(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_apart_begin(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_apart_next(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_apart_next(a, b, c, d, e, f, g, h, i);
}
Word kal_map_file(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_map_file(a, b, c, d, e, f, g, h, i);
}
Word kal_map_sync(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_map_sync(a, b, c, d, e, f, g, h, i);
}
Word kal_map_release(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_map_release(a, b, c, d, e, f, g, h, i);
}
Word kal_prof_active(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_prof_active(a, b, c, d, e, f, g, h, i);
}
Word kal_prof_counter(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_prof_counter(a, b, c, d, e, f, g, h, i);
}
Word kal_prof_mark(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_prof_mark(a, b, c, d, e, f, g, h, i);
}
Word kal_prof_sample_begin(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_prof_sample_begin(a, b, c, d, e, f, g, h, i);
}
Word kal_prof_sample_take(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_prof_sample_take(a, b, c, d, e, f, g, h, i);
}
Word kal_prof_sample_end(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_prof_sample_end(a, b, c, d, e, f, g, h, i);
}
Word kal_prof_touch_begin(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_prof_touch_begin(a, b, c, d, e, f, g, h, i);
}
Word kal_prof_touch_take(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_prof_touch_take(a, b, c, d, e, f, g, h, i);
}
Word kal_prof_touch_end(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_prof_touch_end(a, b, c, d, e, f, g, h, i);
}
Word kal_time_props(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_time_props(a, b, c, d, e, f, g, h, i);
}
Word kal_random_props(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_random_props(a, b, c, d, e, f, g, h, i);
}
Word kal_task_props(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_task_props(a, b, c, d, e, f, g, h, i);
}
Word kal_region_props(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_region_props(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_close_dir(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_close_dir(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_close_file(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_close_file(a, b, c, d, e, f, g, h, i);
}
Word kal_fs_stream(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_fs_stream(a, b, c, d, e, f, g, h, i);
}
Word kal_process_props(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_props(a, b, c, d, e, f, g, h, i);
}
Word kal_process_channel(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_channel(a, b, c, d, e, f, g, h, i);
}
Word kal_process_channel_close(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                               Word i) {
    return program_kal_process_channel_close(a, b, c, d, e, f, g, h, i);
}
Word kal_process_close(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_close(a, b, c, d, e, f, g, h, i);
}
Word kal_process_job_close(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_process_job_close(a, b, c, d, e, f, g, h, i);
}
Word kal_net_props(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_net_props(a, b, c, d, e, f, g, h, i);
}
Word kal_net_connect(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_net_connect(a, b, c, d, e, f, g, h, i);
}
Word kal_net_connect_at(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_net_connect_at(a, b, c, d, e, f, g, h, i);
}
Word kal_net_listen(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_net_listen(a, b, c, d, e, f, g, h, i);
}
Word kal_net_listen_at(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_net_listen_at(a, b, c, d, e, f, g, h, i);
}
Word kal_net_accept(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_net_accept(a, b, c, d, e, f, g, h, i);
}
Word kal_net_shutdown(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_net_shutdown(a, b, c, d, e, f, g, h, i);
}
Word kal_net_peer(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_net_peer(a, b, c, d, e, f, g, h, i);
}
Word kal_net_local(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_net_local(a, b, c, d, e, f, g, h, i);
}
Word kal_net_listener_local(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                            Word i) {
    return program_kal_net_listener_local(a, b, c, d, e, f, g, h, i);
}
Word kal_net_stream(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_net_stream(a, b, c, d, e, f, g, h, i);
}
Word kal_net_close(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_net_close(a, b, c, d, e, f, g, h, i);
}
Word kal_net_close_listener(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h,
                            Word i) {
    return program_kal_net_close_listener(a, b, c, d, e, f, g, h, i);
}
Word kal_datagram_close(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_datagram_close(a, b, c, d, e, f, g, h, i);
}
Word kal_datagram_props(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_kal_datagram_props(a, b, c, d, e, f, g, h, i);
}
Word oki_at_end(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_oki_at_end(a, b, c, d, e, f, g, h, i);
}
Word oki_exit(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_oki_exit(a, b, c, d, e, f, g, h, i);
}
Word oki_each(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_oki_each(a, b, c, d, e, f, g, h, i);
}
Word oki_containing(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_oki_containing(a, b, c, d, e, f, g, h, i);
}
Word oki_base(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_oki_base(a, b, c, d, e, f, g, h, i);
}
Word oki_hold(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_oki_hold(a, b, c, d, e, f, g, h, i);
}
Word oki_close(Word a, Word b, Word c, Word d, Word e, Word f, Word g, Word h, Word i) {
    return program_oki_close(a, b, c, d, e, f, g, h, i);
}
// Nothing can be started beside the program there is.
int kal_process_spawn(const void*, const char*, okal::Size, const char**, const okal::Size*,
                      okal::Size, const char**, const okal::Size*, okal::Size, const void*, void*) {
    return okal::kNotSupported;
}

}  // extern "C"
