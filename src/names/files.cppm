// openkal.fs and openkal.map.
export module okal.names:files;
import okal.library;
import okal;
import :entry;
import :streams;
import :time;

namespace okal::names {

Size longest_name() {
    return Volume::kNameLimit;
}

int rename(Guard& guard, files::Name from, files::Name to) {
    return files::rename(guard, from, to, 0);
}

}  // namespace okal::names

export namespace okal::names {

inline constexpr std::array kFiles{
    does<nothing<kNotSupported>>("kal_fs_apart_begin"),
    does<nothing<kNotSupported>>("kal_fs_apart_next"),
    does<files::capacity>("kal_fs_capacity"),
    does<nothing<kNotSupported>>("kal_fs_dir_apart"),
    makes<files::attenuate>("kal_fs_dir_attenuate"),
    does<files::file_info>("kal_fs_file_info"),
    does<files::flush_directory>("kal_fs_flush_dir"),
    makes<files::hard_link>("kal_fs_hard_link"),
    does<files::info>("kal_fs_info"),
    makes<files::link>("kal_fs_link_create"),
    does<files::read_link>("kal_fs_link_read"),
    makes<files::list_begin>("kal_fs_list_begin"),
    does<files::list_next>("kal_fs_list_next"),
    does<files::list_next_info>("kal_fs_list_next_info"),
    does<files::lock>("kal_fs_lock"),
    does<longest_name>("kal_fs_max_name"),
    makes<files::make_directory>("kal_fs_mkdir"),
    makes<files::open>("kal_fs_open"),
    makes<files::open_directory>("kal_fs_open_dir"),
    does<files::preopen>("kal_fs_preopen"),
    does<files::preopen_count, Answer::zero>("kal_fs_preopen_count"),
    does<files::properties, Answer::zero>("kal_fs_props"),
    does<files::read_at>("kal_fs_read_at"),
    does<files::remove>("kal_fs_remove"),
    makes<rename>("kal_fs_rename"),
    makes<files::rename>("kal_fs_rename_flags"),
    does<files::resolved_name>("kal_fs_resolved_name"),
    does<files::seek>("kal_fs_seek"),
    does<files::set_executable_at>("kal_fs_set_executable_at"),
    does<files::set_modified>("kal_fs_set_modified"),
    does<files::set_modified_at>("kal_fs_set_modified_at"),
    does<files::set_writable_at>("kal_fs_set_writable_at"),
    does<files::truncate>("kal_fs_truncate"),
    does<files::unlock>("kal_fs_unlock"),
    does<files::write_at>("kal_fs_write_at"),
    // Until version 0.27.
    does<close<Handle::directory>>("kal_fs_close_dir"),
    does<close<Handle::file>>("kal_fs_close_file"),
    does<itself_if_stream, Answer::zero>("kal_fs_stream"),
};

inline constexpr std::array kMap{
    makes<files::map>("kal_map_file"),
    does<files::map_release>("kal_map_release"),
    does<files::map_sync>("kal_map_sync"),
};

}  // namespace okal::names
