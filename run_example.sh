#!/bin/bash
# Example script to run all solutions and generate analysis

echo "======================================"
echo "Dining Philosophers - Example Run"
echo "======================================"
echo ""

# Check if compiled
if [ ! -f "./dining_philosophers" ]; then
    echo "Compiling program..."
    gcc -Wall -Wextra -pthread -O2 -o dining_philosophers dining_philosophers.c
    if [ $? -ne 0 ]; then
        echo "Compilation failed. Please check your C compiler installation."
        exit 1
    fi
    echo "Compilation successful!"
    echo ""
fi

# Create CSV header
echo "solution,philosophers,total_meals,time,deadlock,p0,p1,p2,p3,p4,p5,p6,p7,p8,p9" > results.csv

echo "Running simulations (this will take a few minutes)..."
echo ""

# Run each solution with different philosopher counts
for solution in 1 2 3 4; do
    case $solution in
        1) sol_name="Resource Hierarchy" ;;
        2) sol_name="Arbitrator (Waiter)" ;;
        3) sol_name="Chandy/Misra" ;;
        4) sol_name="Timeout" ;;
    esac
    
    echo "Testing $sol_name..."
    
    for philosophers in 3 5 7; do
        echo "  - $philosophers philosophers (10 second run)..."
        ./dining_philosophers -s $solution -n $philosophers -t 10 | grep "CSV_DATA:" | cut -d: -f2 >> results.csv
    done
    echo ""
done

echo "Simulations complete!"
echo ""

# Check if Python is available
if command -v python3 &> /dev/null; then
    echo "Generating analysis charts..."
    python3 analyze.py
    echo ""
    echo "Analysis complete!"
    echo ""
    echo "Generated files:"
    echo "  - results.csv"
    echo "  - meal_distribution.png"
    echo "  - performance_comparison.png"
    echo "  - deadlock_analysis.png"
else
    echo "Python3 not found. Skipping chart generation."
    echo "Results saved to results.csv"
    echo ""
    echo "To generate charts, install Python 3 and run:"
    echo "  pip3 install matplotlib numpy"
    echo "  python3 analyze.py"
fi

echo ""
echo "======================================"
echo "Example run complete!"
echo "======================================"
