# Quick Start Guide - Dining Philosophers

## TL;DR - Get Started in 3 Steps

### Step 1: Compile
```bash
gcc -Wall -Wextra -pthread -O2 -o dining_philosophers dining_philosophers.c
```

### Step 2: Run
```bash
./dining_philosophers -s 1 -n 5 -t 10
```

### Step 3: Analyze (Optional)
```bash
# Install Python dependencies first
pip3 install matplotlib numpy

# Run the example script
./run_example.sh
```

---

## What Each Solution Does

### Solution 1: Resource Hierarchy (Recommended)
```bash
./dining_philosophers -s 1 -n 5 -t 20
```
- **Best for:** Learning deadlock prevention
- **Result:** No deadlock, good performance
- **How:** Always pick up lower-numbered fork first

### Solution 2: Arbitrator (Waiter)
```bash
./dining_philosophers -s 2 -n 5 -t 20
```
- **Best for:** Understanding centralized control
- **Result:** No deadlock, but slow (one eats at a time)
- **How:** Central waiter grants permission

### Solution 3: Chandy/Misra
```bash
./dining_philosophers -s 3 -n 5 -t 20
```
- **Best for:** Advanced distributed systems
- **Result:** No deadlock, excellent fairness
- **How:** Token-based distributed approach

### Solution 4: Timeout
```bash
./dining_philosophers -s 4 -n 5 -t 20
```
- **Best for:** Understanding timeout-based recovery
- **Result:** Prevents permanent deadlock
- **How:** Release forks if can't get both quickly

---

## Understanding the Output

### While Running:
```
Philosophers: TTEHT | Meals: 42
```
- **T** = Thinking 🤔
- **H** = Hungry (waiting) 😤
- **E** = Eating 🍝

### After Completion:
```
=== SIMULATION RESULTS ===
Solution: Resource Hierarchy
Number of philosophers: 5
Total meals: 156
Deadlock detected: NO

Meals per philosopher:
Philosopher 0: 32 meals (20.5%)
Philosopher 1: 31 meals (19.9%)
...
```

---

## Common Commands

### Quick Test All Solutions
```bash
# Test each solution for 10 seconds
./dining_philosophers -s 1 -t 10  # Resource Hierarchy
./dining_philosophers -s 2 -t 10  # Arbitrator
./dining_philosophers -s 3 -t 10  # Chandy/Misra
./dining_philosophers -s 4 -t 10  # Timeout
```

### Test Different Philosopher Counts
```bash
./dining_philosophers -s 1 -n 3 -t 10   # 3 philosophers
./dining_philosophers -s 1 -n 5 -t 10   # 5 philosophers
./dining_philosophers -s 1 -n 7 -t 10   # 7 philosophers
```

### Generate Full Analysis
```bash
./run_example.sh
# This will:
# 1. Compile the program
# 2. Run all solutions with 3, 5, and 7 philosophers
# 3. Generate charts (if Python is installed)
```

---

## Troubleshooting

### "gcc: command not found"
Install a C compiler:
```bash
# Ubuntu/Debian
sudo apt-get install build-essential

# macOS
xcode-select --install

# Fedora/RHEL
sudo dnf install gcc
```

### "Python not found" or chart generation fails
Install Python and dependencies:
```bash
# Install Python 3
sudo apt-get install python3 python3-pip  # Ubuntu/Debian

# Install required libraries
pip3 install matplotlib numpy
```

### Program hangs
- This might be intentional (testing deadlock)
- Press `Ctrl+C` to stop
- Try a different solution (e.g., `-s 1` instead of `-s 4`)

---

## What to Look For

### Good Signs ✅
- All philosophers get roughly equal meals (around 20% each for 5 philosophers)
- No deadlock detected
- High total meal count

### Bad Signs ❌
- One philosopher gets 0% or very few meals (starvation)
- "DEADLOCK DETECTED" message
- All philosophers stuck in "H" (Hungry) state

---

## Next Steps

1. **Read the full documentation:** `README_PHILOSOPHERS.md`
2. **Experiment:** Try different parameters
3. **Analyze:** Compare solutions using the charts
4. **Learn:** Understand why each solution works (or doesn't)

---

## Quick Reference

| Flag | Description | Example |
|------|-------------|---------|
| `-s` | Solution (1-4) | `-s 1` |
| `-n` | Number of philosophers (3-10) | `-n 5` |
| `-t` | Time in seconds | `-t 20` |
| `-h` | Show help | `-h` |

**Default:** `-s 1 -n 5 -t 30`

---

## Example Session

```bash
# Compile
$ gcc -Wall -Wextra -pthread -O2 -o dining_philosophers dining_philosophers.c

# Run Resource Hierarchy with 5 philosophers for 15 seconds
$ ./dining_philosophers -s 1 -n 5 -t 15

Starting Dining Philosophers Simulation
Solution: Resource Hierarchy
Philosophers: 5
Simulation time: 15 seconds

Philosophers: EETHT | Meals: 87

=== SIMULATION RESULTS ===
Solution: Resource Hierarchy
Number of philosophers: 5
Total meals: 87
Simulation time: 15 seconds
Deadlock detected: NO

Meals per philosopher:
Philosopher 0: 18 meals (20.7%)
Philosopher 1: 17 meals (19.5%)
Philosopher 2: 17 meals (19.5%)
Philosopher 3: 18 meals (20.7%)
Philosopher 4: 17 meals (19.5%)
```

---

**Ready to start? Run the first command and watch the philosophers dine! 🍝**
