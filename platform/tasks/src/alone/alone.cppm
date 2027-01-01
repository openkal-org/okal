// One program on a processor of its own, with nothing below it: openkal.abort, openkal.task and
// openkal.time. Nothing is given out as it runs: whoever builds the program says for how many tasks
// there is room, and what lies outside the processor is the board's.
export module okal.alone;
import mcpplibs.openarch;
import openkal.types;
import okal.tasks;

export namespace okal::alone {

struct Task : tasks::Entry {
    arch::context context = {};
    void (*entry)(void*) = nullptr;
    void* argument = nullptr;
    kal_u32 ended = 0;  // a word for whoever waits for its end
    bool is_taken = false;
};

// Room for so many tasks, the first of which runs `main', with a stack of so many bytes each.
template <unsigned kTasks, unsigned kStack>
struct Room {
    Task tasks[kTasks];
    alignas(16) unsigned char stacks[kTasks][kStack] = {};
};
struct Space {
    Task* tasks;
    unsigned char* stacks;
    unsigned count;
    kal_uintptr stack_size;

    template <unsigned kTasks, unsigned kStack>
    constexpr Space(Room<kTasks, kStack>& room)
        : tasks(room.tasks), stacks(room.stacks[0]), count(kTasks), stack_size(kStack) {}
};

// The board has memory and a stack: the program runs from here on.
[[noreturn]] void begin();
// An interrupt came; whoever is due before the running task goes on as it ends. Said by the board's
// own handler where the processor has one for each interrupt.
void interrupted(arch::trap_frame& frame);

}  // namespace okal::alone

// Of no module, so that the program and its board define them.
export extern "C++" {
    namespace okal {

    alone::Space room();

    namespace board {
    // Nanoseconds, of a clock that only goes forward.
    tasks::Time now();
    // An interrupt is to come at that time; one that comes earlier, and again then, does as well.
    void interrupt_at(tasks::Time);
    // It came: the device is told so.
    void interrupt_taken();
    // What a program is ended with, and why.
    [[noreturn]] void end(int status, const char* why, kal_uintptr size);
    }  // namespace board

    }  // namespace okal
}
