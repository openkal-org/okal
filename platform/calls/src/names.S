// Each function of openkal as a program has it: it goes on to the kernel's, whose address `okal_begin'
// writes beside its name.
#if defined(__x86_64__)
#define GO_ON(where) jmpq *where(%rip)
#elif defined(__aarch64__)
#define GO_ON(where) adrp x16, where; ldr x16, [x16, :lo12:where]; br x16
#elif defined(__riscv)
#define GO_ON(where) ld t1, where; jr t1
#endif

    .macro gate name
    .section .rodata.okal, "a"
okal_name_\name:
    .asciz "\name"
    .section .data.okal, "aw"
    .quad okal_name_\name
okal_gate_\name:
    .quad 0
    .text
    .globl \name
    .type \name, %function
    .balign 4
\name:
    GO_ON(okal_gate_\name)
    .size \name, . - \name
    .endm

    .section .data.okal, "aw"
    .balign 8
    .globl okal_gates
okal_gates:

    gate kal_abort
    gate kal_alloc
    gate kal_close
    gate kal_conn_accept
    gate kal_conn_adopt
    gate kal_conn_endpoint
    gate kal_conn_limits
    gate kal_conn_listen
    gate kal_conn_open
    gate kal_conn_pair
    gate kal_conn_recv
    gate kal_conn_send
    gate kal_conn_shutdown
    gate kal_datagram_local
    gate kal_datagram_open
    gate kal_datagram_recv_from
    gate kal_datagram_send_to
    gate kal_debug_symbolize
    gate kal_env_arg
    gate kal_env_arg_count
    gate kal_env_image
    gate kal_env_loader
    gate kal_env_resources
    gate kal_env_system
    gate kal_env_var
    gate kal_env_var_at
    gate kal_env_var_count
    gate kal_event_accept
    gate kal_event_cancel
    gate kal_event_exit
    gate kal_event_open
    gate kal_event_post
    gate kal_event_read
    gate kal_event_recv
    gate kal_event_send
    gate kal_event_wait
    gate kal_event_watch
    gate kal_event_write
    gate kal_exec_alloc
    gate kal_exec_alloc_at
    gate kal_exec_free
    gate kal_exec_granularity
    gate kal_exec_map_part
    gate kal_exec_publish
    gate kal_exec_publish_part
    gate kal_exec_seal_part
    gate kal_exit
    gate kal_free
    gate kal_fs_apart_begin
    gate kal_fs_apart_next
    gate kal_fs_capacity
    gate kal_fs_dir_apart
    gate kal_fs_dir_attenuate
    gate kal_fs_file_info
    gate kal_fs_flush_dir
    gate kal_fs_hard_link
    gate kal_fs_info
    gate kal_fs_link_create
    gate kal_fs_link_read
    gate kal_fs_list_begin
    gate kal_fs_list_next
    gate kal_fs_list_next_info
    gate kal_fs_lock
    gate kal_fs_max_name
    gate kal_fs_mkdir
    gate kal_fs_open
    gate kal_fs_open_dir
    gate kal_fs_preopen
    gate kal_fs_preopen_count
    gate kal_fs_props
    gate kal_fs_read_at
    gate kal_fs_remove
    gate kal_fs_rename
    gate kal_fs_rename_flags
    gate kal_fs_resolved_name
    gate kal_fs_seek
    gate kal_fs_set_executable_at
    gate kal_fs_set_modified
    gate kal_fs_set_modified_at
    gate kal_fs_set_writable_at
    gate kal_fs_truncate
    gate kal_fs_unlock
    gate kal_fs_write_at
    gate kal_interfaces
    gate kal_map_file
    gate kal_map_release
    gate kal_map_sync
    gate kal_memory_granularity
    gate kal_memory_info
    gate kal_process_end_as_requested
    gate kal_process_info
    gate kal_process_job_create
    gate kal_process_job_enter
    gate kal_process_job_foreground
    gate kal_process_job_limit
    gate kal_process_job_members
    gate kal_process_job_observe
    gate kal_process_job_open
    gate kal_process_job_pause
    gate kal_process_job_reference
    gate kal_process_job_resume
    gate kal_process_job_retire
    gate kal_process_job_terminate
    gate kal_process_job_usage
    gate kal_process_limits
    gate kal_process_name
    gate kal_process_open_id
    gate kal_process_pipe
    gate kal_process_self
    gate kal_process_spawn
    gate kal_process_stop_requested
    gate kal_process_terminate
    gate kal_process_wait
    gate kal_prof_active
    gate kal_prof_counter
    gate kal_prof_mark
    gate kal_prof_sample_begin
    gate kal_prof_sample_end
    gate kal_prof_sample_take
    gate kal_prof_touch_begin
    gate kal_prof_touch_end
    gate kal_prof_touch_take
    gate kal_props
    gate kal_random_fill
    gate kal_region_commit
    gate kal_region_decommit
    gate kal_region_discard
    gate kal_region_release
    gate kal_region_reserve
    gate kal_secret_get
    gate kal_secret_open
    gate kal_secret_put
    gate kal_secret_remove
    gate kal_space_start
    gate kal_stderr
    gate kal_stdin
    gate kal_stdout
    gate kal_stream_flush
    gate kal_stream_of
    gate kal_stream_props
    gate kal_stream_read
    gate kal_stream_write
    gate kal_task_cores
    gate kal_task_current
    gate kal_task_join
    gate kal_task_parallelism
    gate kal_task_set_priority
    gate kal_task_stack
    gate kal_task_start
    gate kal_task_start_sized
    gate kal_task_wait
    gate kal_task_wake
    gate kal_task_yield
    gate kal_terminal_get_mode
    gate kal_terminal_props
    gate kal_terminal_set_mode
    gate kal_terminal_size
    gate kal_time_monotonic
    gate kal_time_monotonic_granularity
    gate kal_time_sleep
    gate kal_time_wall
    gate kal_timeout_accept
    gate kal_timeout_conn_open
    gate kal_timeout_granularity
    gate kal_timeout_read
    gate kal_timeout_recv_from
    gate kal_timeout_wait_process
    gate kal_timeout_write
    gate kal_version
    gate okal_image

    .section .data.okal, "aw"
    .globl okal_gates_end
okal_gates_end:

    .section .note.GNU-stack, "", %progbits
