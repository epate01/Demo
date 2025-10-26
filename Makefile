CC = gcc
CFLAGS = -Wall -Wextra -pthread -O2
TARGET = dining_philosophers
SRC = dining_philosophers.c

.PHONY: all clean run test analyze

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET) results.csv *.png

run: $(TARGET)
	./$(TARGET)

# Run all solutions with default settings
test: $(TARGET)
	@echo "Testing Resource Hierarchy Solution..."
	./$(TARGET) -s 1 -t 10
	@echo "\n\nTesting Arbitrator Solution..."
	./$(TARGET) -s 2 -t 10
	@echo "\n\nTesting Chandy/Misra Solution..."
	./$(TARGET) -s 3 -t 10
	@echo "\n\nTesting Timeout Solution..."
	./$(TARGET) -s 4 -t 10

# Run comprehensive analysis
analyze: $(TARGET)
	@echo "Running comprehensive analysis..."
	@echo "solution,philosophers,total_meals,time,deadlock,p0,p1,p2,p3,p4,p5,p6,p7,p8,p9" > results.csv
	@for sol in 1 2 3 4; do \
		for n in 3 5 7; do \
			echo "Testing solution $$sol with $$n philosophers..."; \
			./$(TARGET) -s $$sol -n $$n -t 15 | grep "CSV_DATA:" | cut -d: -f2 >> results.csv; \
		done; \
	done
	@echo "Analysis complete. Results saved to results.csv"
	@if command -v python3 > /dev/null; then \
		python3 analyze.py; \
	else \
		echo "Python3 not found. Install Python to generate charts."; \
	fi

help:
	@echo "Dining Philosophers Makefile"
	@echo ""
	@echo "Targets:"
	@echo "  all      - Build the program (default)"
	@echo "  clean    - Remove compiled files and results"
	@echo "  run      - Build and run with default settings"
	@echo "  test     - Run all 4 solutions with 5 philosophers"
	@echo "  analyze  - Run comprehensive analysis and generate charts"
	@echo "  help     - Show this help message"
	@echo ""
	@echo "Manual usage:"
	@echo "  ./dining_philosophers -s <1-4> -n <3-10> -t <seconds>"
