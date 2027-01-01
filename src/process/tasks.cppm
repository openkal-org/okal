// openkal.task: a task is a worker of its own over the program's memory.
export module okal:tasks;
import okal.library;
import :process;
import :types;

export namespace okal::tasks {

int start(Guard& guard, Word entry, Word argument, Word stack_size, Word out);
int join(Guard& guard, Word task);
int stack(Guard& guard, Word base, Word size);
int wait(Guard& guard, Word address, Word expected, Size nanoseconds);
int wake(Guard& guard, Word address, Word count, Word woken);
void sleep(Guard& guard, Size nanoseconds);

// The calling worker has no more stack: the call at this address is made by another worker
// of the task, and this one waits until it is over. And what that worker does, as the so manyth.
void deeper(Size call);
void carry_on(unsigned slot, unsigned level);
// It is out of the program's code: by itself, by leaving, or by a cause, which ends the program.
void helper_left(unsigned slot, unsigned level, int cause);

}  // namespace okal::tasks
