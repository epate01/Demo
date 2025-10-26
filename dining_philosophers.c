#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <string.h>
#include <stdbool.h>
#include <sys/time.h>

#define MAX_PHILOSOPHERS 10
#define DEFAULT_PHILOSOPHERS 5
#define MAX_SIMULATION_TIME 30  // seconds
#define DEADLOCK_TIMEOUT 5      // seconds
#define MAX_THINK_TIME 100000   // microseconds (100ms)
#define MAX_EAT_TIME 100000     // microseconds (100ms)

// Solution types
typedef enum {
    RESOURCE_HIERARCHY = 1,
    ARBITRATOR = 2,
    CHANDY_MISRA = 3,
    TIMEOUT_SOLUTION = 4
} solution_t;

// Philosopher states
typedef enum {
    THINKING,
    HUNGRY,
    EATING
} state_t;

// Global variables
int num_philosophers = DEFAULT_PHILOSOPHERS;
solution_t current_solution = RESOURCE_HIERARCHY;
pthread_mutex_t *forks;
pthread_mutex_t output_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t stats_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t waiter_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t waiter_cond = PTHREAD_COND_INITIALIZER;

// Statistics
int *meal_count;
int total_meals = 0;
state_t *philosopher_states;
time_t start_time;
bool simulation_running = true;
bool deadlock_detected = false;
time_t last_meal_time;

// Chandy-Misra specific
bool *fork_dirty;
bool *fork_requests;
pthread_mutex_t *fork_request_mutex;

// Arbitrator specific
bool waiter_available = true;

// Function prototypes
void* philosopher_thread(void* arg);
void think(int id);
void eat(int id);
void pick_up_forks(int id);
void put_down_forks(int id);
void print_status();
void check_deadlock();
void initialize_solution();
void cleanup_solution();
void print_statistics();

// Utility functions
void random_delay(int max_microseconds) {
    usleep(rand() % max_microseconds);
}

int left_fork(int id) {
    return id;
}

int right_fork(int id) {
    return (id + 1) % num_philosophers;
}

void update_last_meal_time() {
    pthread_mutex_lock(&stats_mutex);
    last_meal_time = time(NULL);
    pthread_mutex_unlock(&stats_mutex);
}

// Resource Hierarchy Solution
void pick_up_forks_hierarchy(int id) {
    int first_fork = (left_fork(id) < right_fork(id)) ? left_fork(id) : right_fork(id);
    int second_fork = (left_fork(id) < right_fork(id)) ? right_fork(id) : left_fork(id);
    
    pthread_mutex_lock(&forks[first_fork]);
    pthread_mutex_lock(&forks[second_fork]);
    
    philosopher_states[id] = EATING;
}

void put_down_forks_hierarchy(int id) {
    int first_fork = (left_fork(id) < right_fork(id)) ? left_fork(id) : right_fork(id);
    int second_fork = (left_fork(id) < right_fork(id)) ? right_fork(id) : left_fork(id);
    
    philosopher_states[id] = THINKING;
    pthread_mutex_unlock(&forks[second_fork]);
    pthread_mutex_unlock(&forks[first_fork]);
}

// Arbitrator Solution
void pick_up_forks_arbitrator(int id) {
    pthread_mutex_lock(&waiter_mutex);
    while (!waiter_available) {
        pthread_cond_wait(&waiter_cond, &waiter_mutex);
    }
    waiter_available = false;
    pthread_mutex_unlock(&waiter_mutex);
    
    pthread_mutex_lock(&forks[left_fork(id)]);
    pthread_mutex_lock(&forks[right_fork(id)]);
    
    philosopher_states[id] = EATING;
}

void put_down_forks_arbitrator(int id) {
    philosopher_states[id] = THINKING;
    pthread_mutex_unlock(&forks[right_fork(id)]);
    pthread_mutex_unlock(&forks[left_fork(id)]);
    
    pthread_mutex_lock(&waiter_mutex);
    waiter_available = true;
    pthread_cond_signal(&waiter_cond);
    pthread_mutex_unlock(&waiter_mutex);
}

// Chandy-Misra Solution
void pick_up_forks_chandy_misra(int id) {
    // Request left fork
    pthread_mutex_lock(&fork_request_mutex[left_fork(id)]);
    if (fork_dirty[left_fork(id)]) {
        fork_dirty[left_fork(id)] = false;
        pthread_mutex_lock(&forks[left_fork(id)]);
    } else {
        fork_requests[left_fork(id)] = true;
        pthread_mutex_unlock(&fork_request_mutex[left_fork(id)]);
        pthread_mutex_lock(&forks[left_fork(id)]);
        pthread_mutex_lock(&fork_request_mutex[left_fork(id)]);
        fork_requests[left_fork(id)] = false;
    }
    pthread_mutex_unlock(&fork_request_mutex[left_fork(id)]);
    
    // Request right fork
    pthread_mutex_lock(&fork_request_mutex[right_fork(id)]);
    if (fork_dirty[right_fork(id)]) {
        fork_dirty[right_fork(id)] = false;
        pthread_mutex_lock(&forks[right_fork(id)]);
    } else {
        fork_requests[right_fork(id)] = true;
        pthread_mutex_unlock(&fork_request_mutex[right_fork(id)]);
        pthread_mutex_lock(&forks[right_fork(id)]);
        pthread_mutex_lock(&fork_request_mutex[right_fork(id)]);
        fork_requests[right_fork(id)] = false;
    }
    pthread_mutex_unlock(&fork_request_mutex[right_fork(id)]);
    
    philosopher_states[id] = EATING;
}

void put_down_forks_chandy_misra(int id) {
    philosopher_states[id] = THINKING;
    
    // Mark forks as dirty and release them
    pthread_mutex_lock(&fork_request_mutex[left_fork(id)]);
    fork_dirty[left_fork(id)] = true;
    pthread_mutex_unlock(&forks[left_fork(id)]);
    pthread_mutex_unlock(&fork_request_mutex[left_fork(id)]);
    
    pthread_mutex_lock(&fork_request_mutex[right_fork(id)]);
    fork_dirty[right_fork(id)] = true;
    pthread_mutex_unlock(&forks[right_fork(id)]);
    pthread_mutex_unlock(&fork_request_mutex[right_fork(id)]);
}

// Timeout Solution
void pick_up_forks_timeout(int id) {
    struct timespec timeout;
    clock_gettime(CLOCK_REALTIME, &timeout);
    timeout.tv_sec += 1; // 1 second timeout
    
    if (pthread_mutex_timedlock(&forks[left_fork(id)], &timeout) != 0) {
        return; // Timeout, try again later
    }
    
    clock_gettime(CLOCK_REALTIME, &timeout);
    timeout.tv_sec += 1;
    
    if (pthread_mutex_timedlock(&forks[right_fork(id)], &timeout) != 0) {
        pthread_mutex_unlock(&forks[left_fork(id)]);
        return; // Timeout, release left fork and try again later
    }
    
    philosopher_states[id] = EATING;
}

void put_down_forks_timeout(int id) {
    if (philosopher_states[id] == EATING) {
        philosopher_states[id] = THINKING;
        pthread_mutex_unlock(&forks[right_fork(id)]);
        pthread_mutex_unlock(&forks[left_fork(id)]);
    }
}

// Main philosopher functions
void think(int id) {
    philosopher_states[id] = THINKING;
    random_delay(MAX_THINK_TIME);
}

void eat(int id) {
    if (philosopher_states[id] == EATING) {
        pthread_mutex_lock(&stats_mutex);
        meal_count[id]++;
        total_meals++;
        update_last_meal_time();
        pthread_mutex_unlock(&stats_mutex);
        
        random_delay(MAX_EAT_TIME);
    }
}

void pick_up_forks(int id) {
    philosopher_states[id] = HUNGRY;
    
    switch (current_solution) {
        case RESOURCE_HIERARCHY:
            pick_up_forks_hierarchy(id);
            break;
        case ARBITRATOR:
            pick_up_forks_arbitrator(id);
            break;
        case CHANDY_MISRA:
            pick_up_forks_chandy_misra(id);
            break;
        case TIMEOUT_SOLUTION:
            pick_up_forks_timeout(id);
            break;
    }
}

void put_down_forks(int id) {
    switch (current_solution) {
        case RESOURCE_HIERARCHY:
            put_down_forks_hierarchy(id);
            break;
        case ARBITRATOR:
            put_down_forks_arbitrator(id);
            break;
        case CHANDY_MISRA:
            put_down_forks_chandy_misra(id);
            break;
        case TIMEOUT_SOLUTION:
            put_down_forks_timeout(id);
            break;
    }
}

void* philosopher_thread(void* arg) {
    int id = *(int*)arg;
    
    while (simulation_running && !deadlock_detected) {
        think(id);
        pick_up_forks(id);
        eat(id);
        put_down_forks(id);
    }
    
    return NULL;
}

void print_status() {
    pthread_mutex_lock(&output_mutex);
    printf("\rPhilosophers: ");
    for (int i = 0; i < num_philosophers; i++) {
        switch (philosopher_states[i]) {
            case THINKING: printf("T"); break;
            case HUNGRY: printf("H"); break;
            case EATING: printf("E"); break;
        }
    }
    printf(" | Meals: %d", total_meals);
    fflush(stdout);
    pthread_mutex_unlock(&output_mutex);
}

void check_deadlock() {
    time_t current_time = time(NULL);
    if (current_time - last_meal_time > DEADLOCK_TIMEOUT) {
        // Check if all philosophers are hungry
        int hungry_count = 0;
        for (int i = 0; i < num_philosophers; i++) {
            if (philosopher_states[i] == HUNGRY) {
                hungry_count++;
            }
        }
        
        if (hungry_count >= num_philosophers - 1) {
            deadlock_detected = true;
            pthread_mutex_lock(&output_mutex);
            printf("\nDEADLOCK DETECTED!\n");
            pthread_mutex_unlock(&output_mutex);
        }
    }
}

void initialize_solution() {
    // Allocate memory
    forks = malloc(num_philosophers * sizeof(pthread_mutex_t));
    meal_count = calloc(num_philosophers, sizeof(int));
    philosopher_states = malloc(num_philosophers * sizeof(state_t));
    
    // Initialize mutexes
    for (int i = 0; i < num_philosophers; i++) {
        pthread_mutex_init(&forks[i], NULL);
        philosopher_states[i] = THINKING;
    }
    
    // Solution-specific initialization
    if (current_solution == CHANDY_MISRA) {
        fork_dirty = malloc(num_philosophers * sizeof(bool));
        fork_requests = calloc(num_philosophers, sizeof(bool));
        fork_request_mutex = malloc(num_philosophers * sizeof(pthread_mutex_t));
        
        for (int i = 0; i < num_philosophers; i++) {
            fork_dirty[i] = true;
            pthread_mutex_init(&fork_request_mutex[i], NULL);
        }
    }
    
    start_time = time(NULL);
    last_meal_time = start_time;
}

void cleanup_solution() {
    // Destroy mutexes
    for (int i = 0; i < num_philosophers; i++) {
        pthread_mutex_destroy(&forks[i]);
    }
    
    if (current_solution == CHANDY_MISRA) {
        for (int i = 0; i < num_philosophers; i++) {
            pthread_mutex_destroy(&fork_request_mutex[i]);
        }
        free(fork_dirty);
        free(fork_requests);
        free(fork_request_mutex);
    }
    
    // Free memory
    free(forks);
    free(meal_count);
    free(philosopher_states);
}

void print_statistics() {
    printf("\n\n=== SIMULATION RESULTS ===\n");
    printf("Solution: ");
    switch (current_solution) {
        case RESOURCE_HIERARCHY: printf("Resource Hierarchy\n"); break;
        case ARBITRATOR: printf("Arbitrator (Waiter)\n"); break;
        case CHANDY_MISRA: printf("Chandy/Misra\n"); break;
        case TIMEOUT_SOLUTION: printf("Timeout\n"); break;
    }
    
    printf("Number of philosophers: %d\n", num_philosophers);
    printf("Total meals: %d\n", total_meals);
    printf("Simulation time: %ld seconds\n", time(NULL) - start_time);
    printf("Deadlock detected: %s\n", deadlock_detected ? "YES" : "NO");
    
    printf("\nMeals per philosopher:\n");
    for (int i = 0; i < num_philosophers; i++) {
        double percentage = total_meals > 0 ? (double)meal_count[i] / total_meals * 100.0 : 0.0;
        printf("Philosopher %d: %d meals (%.1f%%)\n", i, meal_count[i], percentage);
    }
    
    // Output CSV data for analysis
    printf("\nCSV_DATA:");
    printf("%d,%d,%d,%d,%s", 
           current_solution, num_philosophers, total_meals, 
           (int)(time(NULL) - start_time), deadlock_detected ? "YES" : "NO");
    for (int i = 0; i < num_philosophers; i++) {
        printf(",%d", meal_count[i]);
    }
    printf("\n");
}

void print_usage(char* program_name) {
    printf("Usage: %s [options]\n", program_name);
    printf("Options:\n");
    printf("  -s <solution>    Solution type (1-4):\n");
    printf("                   1: Resource Hierarchy\n");
    printf("                   2: Arbitrator (Waiter)\n");
    printf("                   3: Chandy/Misra\n");
    printf("                   4: Timeout\n");
    printf("  -n <number>      Number of philosophers (3-10, default: 5)\n");
    printf("  -t <seconds>     Simulation time (default: 30)\n");
    printf("  -h               Show this help\n");
}

int main(int argc, char* argv[]) {
    int simulation_time = MAX_SIMULATION_TIME;
    
    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-s") == 0 && i + 1 < argc) {
            current_solution = atoi(argv[++i]);
            if (current_solution < 1 || current_solution > 4) {
                printf("Error: Solution must be 1-4\n");
                return 1;
            }
        } else if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            num_philosophers = atoi(argv[++i]);
            if (num_philosophers < 3 || num_philosophers > MAX_PHILOSOPHERS) {
                printf("Error: Number of philosophers must be 3-10\n");
                return 1;
            }
        } else if (strcmp(argv[i], "-t") == 0 && i + 1 < argc) {
            simulation_time = atoi(argv[++i]);
            if (simulation_time < 1) {
                printf("Error: Simulation time must be positive\n");
                return 1;
            }
        } else if (strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        }
    }
    
    srand(time(NULL));
    
    printf("Starting Dining Philosophers Simulation\n");
    printf("Solution: ");
    switch (current_solution) {
        case RESOURCE_HIERARCHY: printf("Resource Hierarchy\n"); break;
        case ARBITRATOR: printf("Arbitrator (Waiter)\n"); break;
        case CHANDY_MISRA: printf("Chandy/Misra\n"); break;
        case TIMEOUT_SOLUTION: printf("Timeout\n"); break;
    }
    printf("Philosophers: %d\n", num_philosophers);
    printf("Simulation time: %d seconds\n\n", simulation_time);
    
    initialize_solution();
    
    // Create philosopher threads
    pthread_t* threads = malloc(num_philosophers * sizeof(pthread_t));
    int* philosopher_ids = malloc(num_philosophers * sizeof(int));
    
    for (int i = 0; i < num_philosophers; i++) {
        philosopher_ids[i] = i;
        pthread_create(&threads[i], NULL, philosopher_thread, &philosopher_ids[i]);
    }
    
    // Monitor simulation
    time_t end_time = start_time + simulation_time;
    while (time(NULL) < end_time && !deadlock_detected) {
        print_status();
        check_deadlock();
        usleep(100000); // 100ms
    }
    
    simulation_running = false;
    
    // Wait for threads to finish
    for (int i = 0; i < num_philosophers; i++) {
        pthread_join(threads[i], NULL);
    }
    
    print_statistics();
    
    cleanup_solution();
    free(threads);
    free(philosopher_ids);
    
    return 0;
}