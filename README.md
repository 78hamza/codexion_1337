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

