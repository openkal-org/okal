// Who runs when, on a processor whose clock is a number: every run is the same.
import std;
import mcpplibs.mtest;
import okal.tasks;
import openkal.types;

using namespace okal::tasks;
using namespace mcpplibs::mtest;

namespace {

// A task is a thread here, and one of them goes on at a time.
struct Task : Entry {
    std::function<void()> work;
    std::binary_semaphore turn{0};
    Time ran = 0;
    std::thread thread;
};

struct Machine {
    static constexpr bool kInterrupted = false;
    static inline Time clock = 0, interrupt = kNever;
    static inline bool is_over = false;

    struct Quiet {
        Quiet() {}
    };
    static Time now() {
        return clock;
    }
    static void interrupt_at(Time at) {
        interrupt = at;
    }
    static void rest() {
        expect(fatal(interrupt != kNever)) << "nobody will go on";
        clock = std::max(clock, interrupt);
    }
    static void turn_to(Task& from, Task& to) {
        to.turn.release();
        from.turn.acquire();
        if (is_over)
            throw 0;
    }
};

// A processor and its tasks from the beginning to their end.
class Processor {
public:
    Processor() {
        Machine::clock = 0, Machine::interrupt = kNever, Machine::is_over = false;
        scheduler.first(first_);
    }
    // Those that are not over are left where they are.
    ~Processor() {
        Machine::is_over = true;
        for (const auto& task : tasks_) {
            task->turn.release();
            task->thread.join();
        }
    }

    Task& start(Claim claim, std::function<void(Task&)> work) {
        Task& task = *tasks_.emplace_back(std::make_unique<Task>());
        task.claim = claim;
        task.thread = std::thread([&, work = std::move(work)] {
            task.turn.acquire();
            try {
                if (Machine::is_over)
                    return;
                work(task);
                scheduler.stop();
            } catch (int) {}
        });
        scheduler.start(task);
        return task;
    }
    // Uses the processor for so long, in which whoever is due before it runs.
    void compute(Time nanoseconds) {
        Task& task = scheduler.running();
        while (nanoseconds) {
            scheduler.go_on();
            const Time until =
                Machine::interrupt <= Machine::clock ? Machine::clock + 1 : Machine::interrupt;
            const Time now = std::min(nanoseconds, until - Machine::clock);
            Machine::clock += now;
            task.ran += now;
            nanoseconds -= now;
            if (Machine::clock >= Machine::interrupt)
                scheduler.give_way();
        }
    }
    void sleep_until(Time until) {
        scheduler.wait(nullptr, 0, until);
    }
private:
    Task first_;
    std::vector<std::unique_ptr<Task>> tasks_;
public:
    Scheduler<Machine, Task, 8> scheduler;
};

constexpr Time kMillisecond = 1'000'000, kSecond = 1'000 * kMillisecond;

UTest claims{"what a task has of the processor", [] {
                 "those that claim the same have the same"_test = [] {
                     Processor processor;
                     std::vector<Task*> all;
                     for (int count = 0; count < 5; ++count)
                         all.push_back(&processor.start(Claim::usual,
                                                        [&](Task&) { processor.compute(kNever); }));
                     processor.sleep_until(kSecond);
                     for (const Task* task : all)
                         expect(le(task->ran, 204 * kMillisecond) &&
                                ge(task->ran, 196 * kMillisecond))
                             << task->ran;
                 };
                 "the less one claims the less it has, and it has some"_test = [] {
                     Processor processor;
                     const auto computes = [&](Task&) { processor.compute(kNever); };
                     const Task &usual = processor.start(Claim::usual, computes),
                                &low = processor.start(Claim::low, computes),
                                &background = processor.start(Claim::background, computes);
                     processor.sleep_until(10 * kSecond);
                     const auto share = [](const Task& task) {
                         return task.ran * 1000 / (10 * kSecond);
                     };
                     expect(ge(share(usual), 900U) && le(share(usual), 940U)) << share(usual);
                     expect(ge(share(low), 55U) && le(share(low), 90U)) << share(low);
                     expect(ge(share(background), 3U) && le(share(background), 10U))
                         << share(background);
                 };
                 "one that claims little does not have more for waiting often"_test = [] {
                     Processor processor;
                     processor.start(Claim::usual, [&](Task&) { processor.compute(kNever); });
                     const Task& low = processor.start(Claim::low, [&](Task&) {
                         for (;;)
                             processor.compute(kMillisecond),
                                 processor.sleep_until(Machine::clock + 1);
                     });
                     processor.sleep_until(kSecond);
                     expect(le(low.ran, 50 * kMillisecond)) << low.ran;
                 };
                 "a claim is changed as it runs"_test = [] {
                     Processor processor;
                     const Task &one = processor.start(Claim::usual,
                                                       [&](Task&) {
                                                           processor.scheduler.claim(
                                                               Claim::background);
                                                           processor.compute(kNever);
                                                       }),
                                &other = processor.start(Claim::usual,
                                                         [&](Task&) { processor.compute(kNever); });
                     processor.sleep_until(kSecond);
                     expect(gt(other.ran, 50 * one.ran));
                 };
             }};

UTest lateness_of{"how late a task goes on", [] {
                      "an urgent one is never late, whoever computes"_test = [] {
                          Processor processor;
                          for (int count = 0; count < 20; ++count)
                              processor.start(Claim::usual,
                                              [&](Task&) { processor.compute(kNever); });
                          Time latest = 0;
                          processor.start(Claim::urgent, [&](Task&) {
                              for (Time next = kMillisecond; next < kSecond; next += kMillisecond) {
                                  processor.sleep_until(next);
                                  latest = std::max(latest, Machine::clock - next);
                                  processor.compute(kMillisecond / 10);
                              }
                          });
                          processor.sleep_until(kSecond);
                          expect(eq(latest, Time{0}));
                      };
                      "nor is one that another wakes"_test = [] {
                          Processor processor;
                          kal_u32 word = 0;
                          Time woken = 0, went_on = 0;
                          processor.start(Claim::urgent, [&](Task&) {
                              processor.scheduler.wait(&word, 0, kNever);
                              went_on = Machine::clock;
                          });
                          processor.start(Claim::usual, [&](Task&) {
                              processor.compute(kMillisecond);
                              woken = Machine::clock;
                              processor.scheduler.wake(&word, 1);
                              processor.compute(kMillisecond);
                          });
                          processor.sleep_until(10 * kMillisecond);
                          expect(eq(woken, kMillisecond) && eq(went_on, woken));
                      };
                      "one that waits more than it computes goes before one that computes"_test =
                          [] {
                              Processor processor;
                              processor.start(Claim::usual,
                                              [&](Task&) { processor.compute(kNever); });
                              Time latest = 0;
                              processor.start(Claim::usual, [&](Task&) {
                                  for (Time next = 10 * kMillisecond; next < kSecond;
                                       next += kMillisecond) {
                                      processor.sleep_until(next);
                                      latest = std::max(latest, Machine::clock - next);
                                      processor.compute(kMillisecond / 3);
                                  }
                              });
                              processor.sleep_until(kSecond);
                              expect(eq(latest, Time{0}));
                          };
                  }};

UTest lent{"whoever is waited for", [] {
               "is due no later than whoever waits for it"_test = [] {
                   Processor processor;
                   kal_u32 held = 1;
                   Time waited = 0;
                   Task& holder = processor.start(Claim::background, [&](Task&) {
                       processor.compute(6 * kMillisecond);
                       held = 0;
                       processor.scheduler.wake(&held, 1);
                       processor.scheduler.relax();
                       processor.compute(kNever);
                   });
                   for (int count = 0; count < 10; ++count)
                       processor.start(Claim::usual, [&](Task&) { processor.compute(kNever); });
                   // The holder has had the first of its turns.
                   processor.sleep_until(2 * kSecond);
                   const Time begun = Machine::clock;
                   while (held) {
                       processor.scheduler.hasten(holder);
                       processor.scheduler.wait(&held, 1, kNever);
                   }
                   waited = Machine::clock - begun;
                   expect(le(waited, 50 * kMillisecond)) << waited;
               };
           }};

UTest words{"waiting at a word", [] {
                "whoever waits longest goes on first, as many as are woken"_test = [] {
                    Processor processor;
                    const kal_u32 word = 0, other = 0;
                    std::string order;
                    for (const char name : {'a', 'b', 'c', 'd'})
                        processor.start(Claim::usual, [&, name](Task&) {
                            expect(processor.scheduler.wait(&word, 0, kNever));
                            order += name;
                        });
                    processor.scheduler.yield();
                    expect(eq(processor.scheduler.wake(&other, 9), 0U));
                    expect(eq(processor.scheduler.wake(&word, 3), 3U));
                    processor.scheduler.yield();
                    expect(eq(order, std::string("abc")));
                };
                "a word that holds something else is not waited at"_test = [] {
                    Processor processor;
                    const kal_u32 word = 1;
                    expect(processor.scheduler.wait(&word, 0, kNever));
                };
                "nobody wakes it, and its time comes"_test = [] {
                    Processor processor;
                    const kal_u32 word = 0;
                    expect(!processor.scheduler.wait(&word, 0, 3 * kMillisecond));
                    expect(eq(Machine::clock, 3 * kMillisecond));
                    expect(eq(processor.scheduler.wake(&word, 1), 0U));
                };
                "one that yields without an end does not keep the others from running"_test = [] {
                    Processor processor;
                    kal_u32 word = 0;
                    processor.start(Claim::low, [&](Task&) {
                        processor.compute(kMillisecond);
                        word = 1;
                    });
                    while (!word)
                        processor.compute(1000), processor.scheduler.yield();
                    expect(le(Machine::clock, 60 * kMillisecond));
                };
            }};

// Tasks that compute, sleep, wait and wake at random: what holds for each at any time.
UTest
    any{"whatever tasks do", [] {
            "nobody is ready for longer than its claim and a turn of each other lets it wait"_test =
                [] {
                    for (unsigned seed = 1; seed <= 20; ++seed) {
                        Processor processor;
                        std::mt19937 random(seed);
                        const auto below = [&](Time limit) {
                            return std::uniform_int_distribution<Time>(0, limit - 1)(random);
                        };
                        constexpr unsigned kTasks = 12;
                        std::array<kal_u32, 4> words{};
                        Time worst = 0;
                        for (unsigned count = 0; count < kTasks; ++count) {
                            const auto claim = static_cast<Claim>(below(3));
                            processor.start(claim, [&, claim](Task& task) {
                                for (;;) {
                                    switch (below(4)) {
                                        case 0:
                                            processor.compute(below(10 * kMillisecond));
                                            break;
                                        case 1:
                                            {
                                                const Time until =
                                                    Machine::clock + below(20 * kMillisecond) + 1;
                                                processor.sleep_until(until);
                                                expect(ge(Machine::clock, until));
                                                worst =
                                                    std::max(worst,
                                                             Machine::clock - until -
                                                                 std::min(Machine::clock - until,
                                                                          lateness(claim)));
                                                break;
                                            }
                                        case 2:
                                            processor.scheduler.wait(&words[below(4)], 0,
                                                                     Machine::clock +
                                                                         5 * kMillisecond);
                                            break;
                                        case 3:
                                            processor.scheduler.wake(&words[below(4)], below(3));
                                            break;
                                    }
                                    expect(!task.is_ready && task.until == kNever && !task.word);
                                }
                            });
                        }
                        processor.sleep_until(5 * kSecond);
                        expect(le(worst, kTasks * kTurn)) << "seed" << seed << "worst" << worst;
                    }
                };
        }};

}  // namespace
