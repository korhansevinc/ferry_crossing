# Ferry Crossing Problem 🚢

A multi-threaded synchronization solution implementing the **Ferry Crossing Problem** using POSIX threads and semaphores in C.

## 📋 Overview

The Ferry Crossing Problem is a classic barrier synchronization problem in Operating Systems. This implementation demonstrates:

- Thread synchronization using **semaphores**
- Critical section protection using **mutexes**
- Producer-consumer pattern between ferry and cars
- Barrier synchronization for coordinated actions

### Problem Description

A ferry transports cars between docks:
- Cars arrive at the dock at random intervals (0-1 seconds)
- The ferry waits until it's full (default: 5 cars)
- The ferry travels to the next dock (3 seconds travel time)
- All cars unload before new cars can board
- The cycle repeats for 60 seconds

## 🛠️ Building

### Prerequisites

- GCC compiler
- POSIX-compliant system (Linux/Unix)
- pthread library

### Compilation

```bash
make          # Build the executable
make clean    # Remove compiled files
```

## 🚀 Usage

```bash
./ferry_cross
```

The program runs for 60 seconds and outputs the ferry's journey with timestamps.

### Sample Output

```
[Clock : 0.000] Ferry arrives to new dock
[Clock : 0.055] Car 1 entered the ferry
[Clock : 0.864] Car 2 entered the ferry
[Clock : 1.504] Car 3 entered the ferry
[Clock : 1.878] Car 4 entered the ferry
[Clock : 2.033] Car 5 entered the ferry
[Clock : 2.034] Ferry leaves the dock
[Clock : 5.034] Ferry arrives to new dock
[Clock : 5.034] Car 2 left the ferry
[Clock : 5.034] Car 1 left the ferry
[Clock : 5.034] Car 3 left the ferry
[Clock : 5.034] Car 4 left the ferry
[Clock : 5.034] Car 5 left the ferry
[Clock : 5.244] Car 6 entered the ferry
...
```

## ⚙️ Configuration

You can modify these constants in `ferry_cross.c`:

| Constant | Default | Description |
|----------|---------|-------------|
| `FERRY_CAPACITY` | 5 | Number of cars the ferry can hold |
| `TRAVEL_TIME` | 3 | Travel time between docks (seconds) |
| `PROGRAM_DURATION` | 60 | Total program runtime (seconds) |
| `MAX_CAR_ARRIVAL_DELAY` | 1.0 | Max delay between car arrivals (seconds) |

## 🔄 Synchronization Mechanism

### Semaphores

| Semaphore | Purpose | Who Signals | Who Waits |
|-----------|---------|-------------|-----------|
| `sem_board` | Permission to board | Ferry | Cars |
| `sem_full` | Ferry is full | Last car to board | Ferry |
| `sem_unboard` | Permission to unboard | Ferry | Cars |
| `sem_empty` | Ferry is empty | Last car to leave | Ferry |

### Mutex

- `mutex`: Protects the `cars_on_board` counter from race conditions
- `print_mutex`: Ensures thread-safe console output

### Flow Diagram

```
┌─────────────────────────────────────────────────────────────────┐
│                         FERRY THREAD                            │
├─────────────────────────────────────────────────────────────────┤
│  1. Arrive at dock                                              │
│  2. Enable car generation                                       │
│  3. Signal sem_board (×5) ──────────────┐                       │
│  4. Wait on sem_full  ◄─────────────────┼──────────┐            │
│  5. Disable car generation              │          │            │
│  6. Leave dock                          │          │            │
│  7. Sleep (travel)                      │          │            │
│  8. Arrive at new dock                  │          │            │
│  9. Signal sem_unboard (×5) ────────────┼────┐     │            │
│ 10. Wait on sem_empty  ◄────────────────┼────┼─────┼────┐       │
│ 11. Repeat from step 2                  │    │     │    │       │
└─────────────────────────────────────────┼────┼─────┼────┼───────┘
                                          │    │     │    │
┌─────────────────────────────────────────┼────┼─────┼────┼───────┐
│                         CAR THREAD      │    │     │    │       │
├─────────────────────────────────────────┼────┼─────┼────┼───────┤
│  1. Wait on sem_board  ◄────────────────┘    │     │    │       │
│  2. Lock mutex                               │     │    │       │
│  3. Increment cars_on_board                  │     │    │       │
│  4. Unlock mutex                             │     │    │       │
│  5. Print "entered"                          │     │    │       │
│  6. If full: Signal sem_full ────────────────┼─────┘    │       │
│  7. Wait on sem_unboard  ◄───────────────────┘          │       │
│  8. Lock mutex                                          │       │
│  9. Decrement cars_on_board                             │       │
│ 10. Unlock mutex                                        │       │
│ 11. Print "left"                                        │       │
│ 12. If empty: Signal sem_empty ─────────────────────────┘       │
└─────────────────────────────────────────────────────────────────┘
```

## 📁 File Structure

```
operation_systems_hw_3/
├── ferry_cross.c    # Main source code
├── Makefile         # Build configuration
└── README.md        # This file
```

## 🧵 Thread Architecture

1. **Main Thread**: Initializes resources, creates threads, manages program lifecycle
2. **Ferry Thread**: Controls ferry operations (boarding, travel, unboarding)
3. **Car Generator Thread**: Creates car threads at random intervals
4. **Car Threads**: Represent individual cars (created dynamically)

## 📚 Libraries Used

- `stdio.h` - Standard I/O
- `stdlib.h` - Memory allocation, random numbers
- `unistd.h` - POSIX API (sleep, usleep)
- `pthread.h` - POSIX threads
- `semaphore.h` - POSIX semaphores
- `sys/time.h` - Time functions
- `errno.h` - Error handling
- `stdbool.h` - Boolean type

## ⚠️ Error Handling

All system calls are checked for errors:
- Failed calls print a descriptive message via `perror()`
- Program exits with non-zero status on failure

## 📝 License

This project is part of an Operating Systems course homework assignment.

---

*Operating Systems Homework 3 - Ferry Crossing Problem*

