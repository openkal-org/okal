// A kernel whose programs are openkal's.
//
// A machine is what one kernel holds: programs, files, streams, connections. Whoever runs it is its
// keeper: a web page's worker, or the code a machine of its own starts with. The keeper asks the
// kernel by `control', and the kernel asks the place it runs in by `port'. Whatever runs a task is
// a worker: a worker of a page, a thread, or the processor as the scheduler gives it.
export module okal;
export import :connections;
export import :events;
export import :exec;
export import :files;
export import :guest;
export import :port;
export import :loader;
export import :memory;
export import :object;
export import :control;
export import :process;
export import :programs;
export import :secrets;
export import :space;
export import :store;
export import :stream;
export import :sync;
export import :tasks;
export import :types;
export import :volume;
