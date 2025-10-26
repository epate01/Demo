#!/usr/bin/env python3
"""
Dining Philosophers Analysis Script
Generates charts and statistics from simulation results
"""

import csv
import matplotlib.pyplot as plt
import numpy as np
from collections import defaultdict
import sys

# Solution names
SOLUTION_NAMES = {
    1: "Resource Hierarchy",
    2: "Arbitrator (Waiter)",
    3: "Chandy/Misra",
    4: "Timeout"
}

def read_results(filename='results.csv'):
    """Read simulation results from CSV file"""
    results = []
    try:
        with open(filename, 'r') as f:
            reader = csv.DictReader(f)
            for row in reader:
                results.append(row)
        return results
    except FileNotFoundError:
        print(f"Error: {filename} not found. Run 'make analyze' first.")
        sys.exit(1)

def parse_meal_counts(row):
    """Extract meal counts for each philosopher"""
    meals = []
    for i in range(10):  # Max 10 philosophers
        key = f'p{i}'
        if key in row and row[key]:
            meals.append(int(row[key]))
    return meals

def calculate_fairness(meals):
    """Calculate fairness metric (coefficient of variation)"""
    if not meals or sum(meals) == 0:
        return 0
    mean = np.mean(meals)
    std = np.std(meals)
    return (std / mean) if mean > 0 else 0

def plot_meal_distribution(results):
    """Plot meal distribution per philosopher for each solution"""
    fig, axes = plt.subplots(2, 2, figsize=(15, 12))
    fig.suptitle('Meal Distribution per Philosopher by Solution', fontsize=16, fontweight='bold')
    
    axes = axes.flatten()
    
    for sol_id in range(1, 5):
        ax = axes[sol_id - 1]
        sol_results = [r for r in results if int(r['solution']) == sol_id]
        
        if not sol_results:
            continue
        
        # Group by number of philosophers
        by_philosophers = defaultdict(list)
        for r in sol_results:
            n = int(r['philosophers'])
            by_philosophers[n].append(r)
        
        # Plot for each philosopher count
        x_offset = 0
        colors = ['#FF6B6B', '#4ECDC4', '#45B7D1', '#FFA07A', '#98D8C8']
        
        for n in sorted(by_philosophers.keys()):
            for r in by_philosophers[n]:
                meals = parse_meal_counts(r)
                total = sum(meals)
                if total > 0:
                    percentages = [(m / total * 100) for m in meals]
                    x_positions = np.arange(len(meals)) + x_offset
                    ax.bar(x_positions, percentages, width=0.8, 
                          label=f'{n} philosophers' if x_offset == 0 else '',
                          color=colors[x_offset % len(colors)], alpha=0.7)
                    x_offset += len(meals) + 1
        
        ax.set_title(f'{SOLUTION_NAMES[sol_id]}', fontweight='bold')
        ax.set_xlabel('Philosopher ID')
        ax.set_ylabel('Percentage of Total Meals (%)')
        ax.axhline(y=20, color='r', linestyle='--', alpha=0.3, label='Ideal (20% for 5)')
        ax.grid(True, alpha=0.3)
        ax.legend()
    
    plt.tight_layout()
    plt.savefig('meal_distribution.png', dpi=300, bbox_inches='tight')
    print("Generated: meal_distribution.png")

def plot_total_meals_comparison(results):
    """Compare total meals before deadlock across solutions"""
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(15, 6))
    fig.suptitle('Performance Comparison Across Solutions', fontsize=16, fontweight='bold')
    
    # Group by solution and philosopher count
    data = defaultdict(lambda: defaultdict(list))
    for r in results:
        sol = int(r['solution'])
        n = int(r['philosophers'])
        meals = int(r['total_meals'])
        data[sol][n].append(meals)
    
    # Plot 1: Total meals by solution
    solutions = sorted(data.keys())
    philosopher_counts = sorted(set(n for sol_data in data.values() for n in sol_data.keys()))
    
    x = np.arange(len(solutions))
    width = 0.25
    
    for i, n in enumerate(philosopher_counts):
        meals_avg = []
        for sol in solutions:
            if n in data[sol]:
                meals_avg.append(np.mean(data[sol][n]))
            else:
                meals_avg.append(0)
        
        ax1.bar(x + i * width, meals_avg, width, 
               label=f'{n} philosophers', alpha=0.8)
    
    ax1.set_xlabel('Solution')
    ax1.set_ylabel('Average Total Meals')
    ax1.set_title('Total Meals by Solution and Philosopher Count')
    ax1.set_xticks(x + width)
    ax1.set_xticklabels([SOLUTION_NAMES[s] for s in solutions], rotation=15, ha='right')
    ax1.legend()
    ax1.grid(True, alpha=0.3, axis='y')
    
    # Plot 2: Fairness comparison
    fairness_data = defaultdict(lambda: defaultdict(list))
    for r in results:
        sol = int(r['solution'])
        n = int(r['philosophers'])
        meals = parse_meal_counts(r)
        fairness = calculate_fairness(meals)
        fairness_data[sol][n].append(fairness)
    
    for i, n in enumerate(philosopher_counts):
        fairness_avg = []
        for sol in solutions:
            if n in fairness_data[sol]:
                fairness_avg.append(np.mean(fairness_data[sol][n]))
            else:
                fairness_avg.append(0)
        
        ax2.bar(x + i * width, fairness_avg, width, 
               label=f'{n} philosophers', alpha=0.8)
    
    ax2.set_xlabel('Solution')
    ax2.set_ylabel('Fairness (Lower is Better)')
    ax2.set_title('Fairness Comparison (Coefficient of Variation)')
    ax2.set_xticks(x + width)
    ax2.set_xticklabels([SOLUTION_NAMES[s] for s in solutions], rotation=15, ha='right')
    ax2.legend()
    ax2.grid(True, alpha=0.3, axis='y')
    
    plt.tight_layout()
    plt.savefig('performance_comparison.png', dpi=300, bbox_inches='tight')
    print("Generated: performance_comparison.png")

def plot_deadlock_analysis(results):
    """Analyze deadlock occurrences"""
    fig, ax = plt.subplots(figsize=(12, 6))
    fig.suptitle('Deadlock Analysis by Solution', fontsize=16, fontweight='bold')
    
    # Count deadlocks
    deadlock_counts = defaultdict(lambda: defaultdict(int))
    total_runs = defaultdict(lambda: defaultdict(int))
    
    for r in results:
        sol = int(r['solution'])
        n = int(r['philosophers'])
        deadlock = r['deadlock'].strip().upper() == 'YES'
        
        total_runs[sol][n] += 1
        if deadlock:
            deadlock_counts[sol][n] += 1
    
    # Calculate percentages
    solutions = sorted(total_runs.keys())
    philosopher_counts = sorted(set(n for sol_data in total_runs.values() for n in sol_data.keys()))
    
    x = np.arange(len(solutions))
    width = 0.25
    
    for i, n in enumerate(philosopher_counts):
        percentages = []
        for sol in solutions:
            if n in total_runs[sol] and total_runs[sol][n] > 0:
                pct = (deadlock_counts[sol][n] / total_runs[sol][n]) * 100
                percentages.append(pct)
            else:
                percentages.append(0)
        
        ax.bar(x + i * width, percentages, width, 
              label=f'{n} philosophers', alpha=0.8)
    
    ax.set_xlabel('Solution')
    ax.set_ylabel('Deadlock Occurrence (%)')
    ax.set_title('Percentage of Runs Ending in Deadlock')
    ax.set_xticks(x + width)
    ax.set_xticklabels([SOLUTION_NAMES[s] for s in solutions], rotation=15, ha='right')
    ax.legend()
    ax.grid(True, alpha=0.3, axis='y')
    
    plt.tight_layout()
    plt.savefig('deadlock_analysis.png', dpi=300, bbox_inches='tight')
    print("Generated: deadlock_analysis.png")

def print_summary_statistics(results):
    """Print summary statistics"""
    print("\n" + "="*70)
    print("SUMMARY STATISTICS")
    print("="*70)
    
    for sol_id in range(1, 5):
        sol_results = [r for r in results if int(r['solution']) == sol_id]
        if not sol_results:
            continue
        
        print(f"\n{SOLUTION_NAMES[sol_id]}:")
        print("-" * 70)
        
        by_philosophers = defaultdict(list)
        for r in sol_results:
            n = int(r['philosophers'])
            by_philosophers[n].append(r)
        
        for n in sorted(by_philosophers.keys()):
            runs = by_philosophers[n]
            total_meals = [int(r['total_meals']) for r in runs]
            deadlocks = sum(1 for r in runs if r['deadlock'].strip().upper() == 'YES')
            
            fairness_scores = []
            for r in runs:
                meals = parse_meal_counts(r)
                fairness_scores.append(calculate_fairness(meals))
            
            print(f"  {n} philosophers:")
            print(f"    Average meals: {np.mean(total_meals):.1f} (±{np.std(total_meals):.1f})")
            print(f"    Deadlocks: {deadlocks}/{len(runs)} ({deadlocks/len(runs)*100:.1f}%)")
            print(f"    Fairness: {np.mean(fairness_scores):.3f} (lower is better)")
    
    print("\n" + "="*70)

def main():
    """Main analysis function"""
    print("Dining Philosophers Analysis")
    print("="*70)
    
    results = read_results()
    
    if not results:
        print("No results found in results.csv")
        return
    
    print(f"Loaded {len(results)} simulation results\n")
    
    # Generate plots
    print("Generating charts...")
    plot_meal_distribution(results)
    plot_total_meals_comparison(results)
    plot_deadlock_analysis(results)
    
    # Print statistics
    print_summary_statistics(results)
    
    print("\nAnalysis complete!")
    print("Generated files:")
    print("  - meal_distribution.png")
    print("  - performance_comparison.png")
    print("  - deadlock_analysis.png")

if __name__ == '__main__':
    main()
