*this project has been created as part of the 42 curriculum by hbouzian.*

---

# codexion
> Master the race for resources before the deadline masters you

## Descrioption

Codexion is a concurrency simulation written in C that models mutiple coders competing for a limited number of USB dongles in a shared workspace. Each coder must acquire them before debugging and refactoring. The simulation ends either when every coder has compiled the required number of times, or when one coder burns out from not compiling in time.

The project is a direct extension of the classic Dinning Philosophers problem, with three added constraints: a dongle cooldown period after each release, a fair arbitration schedular (FIFO or EDF) implemented as a priority queue (min-heap), and a seperate monitor thread that detects burnout within 10ms of the actual deadline.

The core challenge is coordiating N threads sharing N resouces in a circular layout, without deadlocks, without starvation, and with milliseconds precision timing.

---

## Instruction

### compilation
```bash
make
```

This produces the `codexion` binary in the project root. Requires `cc` with `-Wall -Werror -Wextra -pthread`.

### Usage

```bash
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug
            time_to_refactor number_of_compiles_required dongle_cooldown 
            scheduler
```

All arguments are mandatory. All time values are in milliseconds. The scheduler must be exactly `fifo` or `edf` *(lowercase)*.

| Arguments | Description |
| --- | --- |
| `number_of_coders` | Number of coder threads and dongles (>= 1) |
| `time_to_burnout` | Max ms a coder can go without starting a compile |
| `time_to_compile` | Time in ms a coder spends compiling (holds both dongles) |
| `time_to_debug` | Time in ms a coder spends debugging (holds no dongles) |
| `time_to_refactor` | Time in ms a coder spends refactoring (holds no dongles) |
| `number_of_compiles_required` | Simulation stops when all coders reach this count |
| `dongle_cooldown` | Ms a dongle remains unavailable after being released |
| `scheduler` | `fifo` (first come first served) or `edf` (earliest deadline first) |

### Examples

```bash
# 5 coders, safe parametres, should complete without burnout
./codexion 5 800 100 100 100 5 50 fifo

# 3 coders, edf scheduler
./codexion 3 800 100 100 100 3 0 edf

# 1 coder edge case
./codexion 1 800 100 100 100 3 0 fifo

# Tight parametres, burnout expected
./codexion 4 300 100 100 100 100 fifo
```

### output format
Every state change is logged as:
```
timestamp_ms coder_id message
```

when message is one of:
- has taken a dongle
- is compiling
- is debugging
- is refactoring
- burned out

### Makefile rules

```bash
make        #build
make clean  #remove object files
make fclean # remove object files and binary
make re     # fclean + build 
```

---

## Blocking cases handled

### Deadlock prevention (Coffman conditions)

Deadlock requires four conditions to hold simultaneously: mutual exclusion, hold and wait, no preemption, and circular wait. The implementation elimninates circular wait by enforcing a **global acquisation order**: each coder always acquires the lower-index dongle first, regadless of which side it sites on physically.

```c
left = coder->id - 1;
right = coder->id % n_coders;
first = (left < right) ? left: right; // always lower index first
second = (left < right) ? right: left;
```

This means no two adjacent can deadlock, if coder N holds dongle `i` waiting for dongle `i + 1`, coder N + 1 will also try to acquire `i` first, so one of tem will get both and proceed.

### 1-coder edge case

with exactly one coder, `left == right == 0`, both indices point to the same dongle. Attempting to acquire it twice causes an instant deadlock. The is a `first != second` guard in `do_compile`: when indices are equal, the coder aquires once and skips the seconds acquisation entirely.

### Starvation prevention

Under FIFO schedulling, requests are served in strict arrival order via the min-heap keyed on `request_timestamp`. A coder that has been waiting longer always has a smaller key and is guaranted to be served before any later arrival.

Under EDF schedulling, the coder with the earliest burnout deadline (`last_compile_time + time_to_burnout`) is served first, This prioritize the most urgent coder and prevent burnout under feasible parametres. Once a coder is enquented, its key does not change, later arrivals with an earlier deadline will naturally sort above it only if theyare genually more urgent.

### Cooldown headling

After a codeer releases a dongle, `released_at = now_ms()` is stamped immediatly. Any waiting coder checks `now_ms() - released_at >= dongle_cooldown` before taking the dongle. This check happens inside `acquire_dongle`'s wait loop under the dongle mutex, preventing any race between the cooldown check and the acquisation.

A dongle that has never been released has `released_at == 0`, which makes the cooldown check always return true, so freshly initialized dongles are immediately available.

When `dongle_cooldown == 0`, the check `now_ms() - 0 >= 0` is always true, so the cooldown is effectively disabled.

### Precise burnout detection

A dedicated monitor thread loops every 1ms and check for each coder:

```c
elapsed = now_ms() + coder[i].last_compile_start;
if (elapsed > time_to_burnout) -> burnout
```

The `last_compile_start` field is updated to `now_ms()` inside `do_compile`, after acquiring both dongle and before calling `usleep`. This means the burnout clock resets at the exact moment compiling begins, not when waiting starts, not after sleeping.

The 1ms monitor interval guarentees detection within 1ms of the actual deadline under normal system load, well within the 10ms requirement.

### Log serialization

All output goes through a single `log_state` function that locks `log_mtx` before  `printf` and unlocks after. No other function writes to stdout. This guarantees that concurent coder and monitor threads can never interleave partial log lines.

---

## Thread Synchronization Mechanisms

### Per-dongle mutex and condition variable (`pthread_mutex_t`, `pthread_cond_t`)

Each dongle has its own `pthread_mutex_t mtx` that protects all its fields: `owner`, `released_at`, and the `waiters` priority queue. Every read or write of these fields happens under this mutex.

The associated `pthread_cond_t cond` is unsed by waiting coders to sleep without busy-looping. When a dongle is released, `pthread_cond_broadcast` wakes all waiters.

The wait always uses `pthread_cond_timedwait` instead of `pthread_cond_wait`, with a 2ms timeout. This ensures that cooldown expiry is detected promptly even without an explicit signal, the thread wakes up, checks `cooldown_finish()`, and proceeds if ready. Plain `cond_wait` would require a signal at exactly the right moment, which is difficult to guarantee.

The wait condition  is always inside a `while` loop, not an `if`:

```c
while (!sim_stopped(sim))
{
    if (i_am_head(d, c) && cooldown_finish(d, sim) && d->owner == -1)
        break;
    pthread_cond_timedwait(&d->cond, &d->mtx, &deadline);
}
```

This guards against spurious wakeups, which POSIX explicitly allows.

### Global stop flag mutex (`stop_mtx`)

The `stop_mtx` flag is accessed from both coder threads and the monitor thread. Rather than declaring it as a plain `volatile int` and relying on memeroy visibility, all reads and writes go through `sim_stopped()` and `set_stop()` whick lock `stop_mtx`. This prevents a coder thread from reading a stale cached value of the flag.

### Log mutex (`log_mtx`)

`sim->log_mtx` serializes all stdout. It is locked for the minimum time needed one `printf` call. It is never held at the sam etime as a dongle mutex wich prevents priority inversion between logging and resource acquisition.

### Race condition prevention example

Consider two coders (A and B) both trying to acquire the same dongle at the same time:


1. Coder A calls `acquire_dongle`: locks `d->mtx`, pushes entry with key = 100.
enters timedwait (automatically releases mutex).
2. Coder B calls `acquire_dongle`: locks `d->mtx` (A released it via timedwait), pushes entry with key = 150, enters timedwait.
3. Previous owner releases: locks `d->mtx`, sets `owner=-1`, stamps `released_at`, broadcasts, unlocks.
4. Both A and B wake. One gets `d->mtx` first, say A. A checks: I am head, (key=100<150), cooldown done, owner == -1 -> breaks, set owner=A->id, pops from teh queue, unlocks.
5. B gets `d->mtx`, checks: I am not head (queue is empty, but I have not been popped yet, actually A already popped itself). B checks `i_am_head` it is not head, B checks `owner == -1` false (A now holds it). B goes back to timedwait.
6. A finishes, releases, stamps `released_at`, broadcasts. B wakes, now owner=-1 and cooldown will expire after `dongle_cooldown` ms.

At no point do two coders hold the same dongle, because the ownership check and the assignment happen atomically under the mutex.

---

## Resources

### Documentation
- [POSIX Threads Programming — Lawrence Livermore National Laboratory](https://hpc-tutorials.llnl.gov/posix/)
- [pthread_cond_timedwait(3) — Linux man pages](https://man7.org/linux/man-pages/man3/pthread_cond_timedwait.3p.html)
- [gettimeofday(2) — Linux man pages](https://man7.org/linux/man-pages/man2/gettimeofday.2.html)
- Dijkstra, E.W. — *"Cooperating Sequential Processes"* (1965) — original Dining Philosophers formulation
- Coffman, E.G. et al. — *"System Deadlocks"* (1971) — the four Coffman conditions
- Liu, C.L. and Layland, J.W. — *"Scheduling Algorithms for Multiprogramming in a Hard-Real-Time Environment"* (1973) — EDF scheduling theory

### AI usage

Claude (Anthropic) was used as a discussion and learning partner throughout this project:

- **Concept learning**: discussing the fundamentals of POSIX threads, mutexes, and condition variables — with annotated examples and interactive exercises to build understanding before writing any project code.
- **Logic discussion**: talking through the overall architecture, the relationships between components, and the algorithms for each file before sitting down to implement them independently.
- **Resource guidance**: getting pointed toward relevant documentation, man pages, and academic references (Dijkstra, Coffman, Liu & Layland) to study the theory behind the synchronization problems being solved.
- **Applied examples**: working through concrete scenarios — cooldown timelines, FIFO vs EDF scheduling with real numbers, deadlock conditions — to solidify understanding through practice rather than passive reading.
- **Debugging discussion**: describing observed misbehavior and reasoning through the cause together, without having code written by AI.

All code in this repository was written by the student. AI was used to understand, not to produce.