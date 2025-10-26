# Dining Philosophers Problem - Implementation and Analysis

## Overview

This project implements the classic **Dining Philosophers Problem**, a fundamental synchronization challenge in computer science. The simulation demonstrates how five (or more) philosophers sitting around a circular table can share forks to eat without causing deadlock or starvation.

## Problem Description

### The Scenario
- **N philosophers** sit around a circular table (default: 5)
- Each philosopher has a plate of spaghetti
- There is **one fork** between each pair of adjacent philosophers
- A philosopher needs **two forks** (left and right) to eat
- Philosophers alternate between **thinking** and **eating**

### The Challenge
Design a solution that:
1. Prevents **deadlock** (all philosophers waiting indefinitely)
2. Prevents **starvation** (some philosopher never gets to eat)
3. Maximizes **concurrency** (multiple philosophers eating simultaneously)
4. Ensures **fairness** (equal opportunity for all philosophers)

## Four Solutions Implemented

### 1. Resource Hierarchy Solution
**Strategy:** Assign a unique number to each fork. Philosophers always pick up the lower-numbered fork first.

**How it works:**
- Forks are numbered 0 to N-1
- Each philosopher picks up the fork with the smaller number first
- This breaks the circular wait condition

**Advantages:**
- ✅ Prevents deadlock completely
- ✅ Simple to implement
- ✅ Good concurrency

**Disadvantages:**
- ⚠️ May cause slight unfairness for certain philosophers

### 2. Arbitrator (Waiter) Solution
**Strategy:** Introduce a central authority (waiter) who grants permission to pick up forks.

**How it works:**
- Only one philosopher can request forks at a time
- The waiter ensures no conflicts occur
- Philosophers must wait for permission

**Advantages:**
- ✅ Prevents deadlock completely
- ✅ Very simple logic
- ✅ Easy to understand

**Disadvantages:**
- ❌ Low concurrency (only one philosopher eats at a time)
- ❌ Bottleneck at the waiter
- ❌ Not scalable

### 3. Chandy/Misra Solution
**Strategy:** Distributed token-based approach where philosophers request forks from neighbors.

**How it works:**
- Forks are initially "dirty" (can be given away)
- When a philosopher finishes eating, their forks become dirty
- Philosophers can request forks from neighbors
- Clean forks are kept, dirty forks are given away

**Advantages:**
- ✅ Prevents deadlock
- ✅ Distributed (no central authority)
- ✅ Good fairness

**Disadvantages:**
- ⚠️ More complex implementation
- ⚠️ Requires message passing between philosophers

### 4. Timeout Solution
**Strategy:** If a philosopher cannot acquire both forks within a time limit, they release any held fork and try again.

**How it works:**
- Philosopher tries to pick up left fork (with timeout)
- Then tries to pick up right fork (with timeout)
- If either times out, release all forks and retry

**Advantages:**
- ✅ Prevents permanent deadlock
- ✅ Simple concept
- ✅ Self-recovering

**Disadvantages:**
- ⚠️ May cause temporary starvation
- ⚠️ Resource waste from retries
- ⚠️ Performance depends on timeout values

## File Structure

```
.
├── dining_philosophers.c    # Main C implementation
├── Makefile                 # Build configuration
├── analyze.py              # Python analysis and chart generation
└── README_PHILOSOPHERS.md  # This file
```

## Compilation and Execution

### Prerequisites
- **C Compiler:** gcc, clang, or any C99-compatible compiler
- **POSIX Threads:** pthread library (usually included)
- **Python 3:** (optional, for chart generation)
- **Python Libraries:** matplotlib, numpy (for analysis)

### Install Python Dependencies
```bash
pip3 install matplotlib numpy
```

### Compilation

#### Using Makefile (if make is available):
```bash
make                    # Compile the program
make clean             # Remove compiled files
make test              # Run all solutions
make analyze           # Run comprehensive analysis
make help              # Show help
```

#### Manual Compilation:
```bash
gcc -Wall -Wextra -pthread -O2 -o dining_philosophers dining_philosophers.c
```

### Running the Simulation

#### Basic Usage:
```bash
./dining_philosophers
```

#### With Options:
```bash
./dining_philosophers -s <solution> -n <philosophers> -t <time>
```

**Options:**
- `-s <1-4>`: Solution type
  - `1` = Resource Hierarchy
  - `2` = Arbitrator (Waiter)
  - `3` = Chandy/Misra
  - `4` = Timeout
- `-n <3-10>`: Number of philosophers (default: 5)
- `-t <seconds>`: Simulation time in seconds (default: 30)
- `-h`: Show help message

#### Examples:
```bash
# Run Resource Hierarchy with 5 philosophers for 20 seconds
./dining_philosophers -s 1 -n 5 -t 20

# Run Timeout solution with 7 philosophers for 15 seconds
./dining_philosophers -s 4 -n 7 -t 15

# Run Arbitrator solution with default settings
./dining_philosophers -s 2
```

## Understanding the Output

### Real-time Display
During simulation, you'll see:
```
Philosophers: TTEHT | Meals: 42
```
- **T** = Thinking
- **H** = Hungry (waiting for forks)
- **E** = Eating

### Final Statistics
After simulation, you'll see:
```
=== SIMULATION RESULTS ===
Solution: Resource Hierarchy
Number of philosophers: 5
Total meals: 156
Simulation time: 30 seconds
Deadlock detected: NO

Meals per philosopher:
Philosopher 0: 32 meals (20.5%)
Philosopher 1: 31 meals (19.9%)
Philosopher 2: 30 meals (19.2%)
Philosopher 3: 33 meals (21.2%)
Philosopher 4: 30 meals (19.2%)
```

### CSV Output
The program outputs CSV data for analysis:
```
CSV_DATA:1,5,156,30,NO,32,31,30,33,30
```
Format: `solution,philosophers,total_meals,time,deadlock,p0,p1,p2,p3,p4,...`

## Analysis and Charts

### Running Analysis
```bash
# Generate results.csv with multiple runs
make analyze

# Or manually:
./dining_philosophers -s 1 -n 5 -t 15 | grep "CSV_DATA:" | cut -d: -f2 >> results.csv
./dining_philosophers -s 2 -n 5 -t 15 | grep "CSV_DATA:" | cut -d: -f2 >> results.csv
# ... repeat for other solutions

# Generate charts
python3 analyze.py
```

### Generated Charts

1. **meal_distribution.png**
   - Shows percentage of meals per philosopher
   - Compares all four solutions
   - Helps identify fairness issues

2. **performance_comparison.png**
   - Compares total meals across solutions
   - Shows fairness metrics (coefficient of variation)
   - Helps identify most efficient solution

3. **deadlock_analysis.png**
   - Shows deadlock occurrence percentage
   - Compares solutions by philosopher count
   - Identifies deadlock-prone configurations

## Key Concepts

### Deadlock
A state where all philosophers are waiting for resources that will never become available.

**Conditions for deadlock (all must be true):**
1. **Mutual Exclusion:** Resources cannot be shared
2. **Hold and Wait:** Holding resources while waiting for more
3. **No Preemption:** Resources cannot be forcibly taken
4. **Circular Wait:** Circular chain of waiting processes

### Starvation
When a philosopher never gets a chance to eat, even though the system is not deadlocked.

### Fairness
Equal opportunity for all philosophers to eat. Measured by:
- **Meal distribution:** How evenly meals are distributed
- **Coefficient of Variation:** Lower values indicate better fairness

### Concurrency
Multiple philosophers eating simultaneously, maximizing throughput.

## Performance Comparison

| Solution | Deadlock Prevention | Concurrency | Fairness | Complexity |
|----------|-------------------|-------------|----------|------------|
| Resource Hierarchy | ✅ Excellent | ⭐⭐⭐⭐ High | ⭐⭐⭐ Good | ⭐⭐ Low |
| Arbitrator | ✅ Excellent | ⭐ Very Low | ⭐⭐⭐⭐ Excellent | ⭐ Very Low |
| Chandy/Misra | ✅ Excellent | ⭐⭐⭐⭐ High | ⭐⭐⭐⭐ Excellent | ⭐⭐⭐⭐ High |
| Timeout | ⭐⭐⭐ Good | ⭐⭐⭐ Medium | ⭐⭐ Fair | ⭐⭐ Low |

## Implementation Details

### Threading
- Each philosopher is a separate POSIX thread (`pthread`)
- Threads run concurrently and independently
- Synchronization via mutexes and condition variables

### Synchronization Primitives
- **Mutexes:** Represent forks (mutual exclusion)
- **Condition Variables:** For waiter signaling (Arbitrator solution)
- **Timed Locks:** For timeout-based acquisition (Timeout solution)

### Timing
- Random delays (0-100ms) for thinking and eating
- Simulates realistic, non-deterministic behavior
- Uses `usleep()` for microsecond precision

### State Tracking
- Real-time monitoring of philosopher states
- Meal counting per philosopher
- Deadlock detection via timeout mechanism

## Troubleshooting

### Compilation Errors

**Error:** `pthread.h: No such file or directory`
- **Solution:** Install pthread library (usually part of glibc)

**Error:** `undefined reference to pthread_create`
- **Solution:** Add `-pthread` flag to compilation

### Runtime Issues

**Issue:** Program hangs indefinitely
- **Cause:** Deadlock occurred (expected for some solutions)
- **Solution:** Use Ctrl+C to terminate, or wait for timeout

**Issue:** Unfair meal distribution
- **Cause:** Some solutions prioritize certain philosophers
- **Solution:** This is expected behavior; compare with other solutions

### Analysis Issues

**Error:** `ModuleNotFoundError: No module named 'matplotlib'`
- **Solution:** `pip3 install matplotlib numpy`

**Error:** `results.csv not found`
- **Solution:** Run simulations first to generate data

## Educational Value

This implementation demonstrates:
1. **Concurrent Programming:** Thread creation and management
2. **Synchronization:** Mutexes, condition variables, semaphores
3. **Deadlock:** Causes, detection, and prevention
4. **Resource Allocation:** Strategies for shared resources
5. **Performance Analysis:** Measuring fairness and efficiency

## Further Exploration

### Experiments to Try
1. **Vary philosopher count:** Test with 3, 5, 7, 10 philosophers
2. **Adjust timing:** Change think/eat durations
3. **Modify timeout values:** See impact on Timeout solution
4. **Add priority:** Give some philosophers higher priority
5. **Implement new solutions:** Try your own approach

### Questions to Investigate
- Which solution is most fair?
- Which solution has highest throughput?
- How does performance scale with philosopher count?
- Can you create a hybrid solution?
- What happens with asymmetric timing?

## References

- Dijkstra, E. W. (1965). "Cooperating sequential processes"
- Chandy, K. M., & Misra, J. (1984). "The drinking philosophers problem"
- Tanenbaum, A. S. "Modern Operating Systems"

## License

This implementation is provided for educational purposes.

## Author

Created as a demonstration of classical synchronization problems in concurrent programming.

---

**Happy Philosophizing! 🍝🍴**
