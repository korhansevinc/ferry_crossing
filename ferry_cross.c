/**
 * Ferry Crossing Problem - Operating Systems Homework 3
 * 
 * This program implements the Ferry Crossing synchronization problem using
 * POSIX threads and semaphores. The ferry transports cars between docks,
 * with proper synchronization to ensure safe boarding and unboarding.
 * 
 * Synchronization Mechanism:
 * - sem_board: Ferry signals to allow cars to board (ferry gives tickets)
 * - sem_full: Last car signals when ferry is full (cars tell ferry it's full)
 * - sem_unboard: Ferry signals when safe to exit (ferry turns on exit light)
 * - sem_empty: Last car signals when all have left (cars confirm ferry is empty)
 * - mutex: Protects the cars_on_board counter from race conditions
 */

/* Feature test macros for POSIX compliance (must be before includes) */
#define _POSIX_C_SOURCE 200809L
#define _BSD_SOURCE
#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/time.h>
#include <errno.h>
#include <stdbool.h>

/* ============================================================================
 * CONSTANTS AND CONFIGURATION
 * ============================================================================ */

#define FERRY_CAPACITY 5          /* Number of cars the ferry can hold */
#define TRAVEL_TIME 3             /* Time in seconds for ferry to travel between docks */
#define PROGRAM_DURATION 60       /* Total program runtime in seconds */
#define MAX_CAR_ARRIVAL_DELAY 1.0 /* Maximum random delay between car arrivals (seconds) */

/* ============================================================================
 * GLOBAL VARIABLES
 * ============================================================================ */

/* Semaphores for synchronization */
sem_t sem_board;    /* Controls car boarding - ferry signals, cars wait */
sem_t sem_full;     /* Signals ferry is full - last car signals, ferry waits */
sem_t sem_unboard;  /* Controls car unboarding - ferry signals, cars wait */
sem_t sem_empty;    /* Signals ferry is empty - last car signals, ferry waits */

/* Mutex for protecting shared counter */
pthread_mutex_t mutex;

/* Shared state variables */
int cars_on_board = 0;              /* Current number of cars on the ferry */
int car_counter = 0;                /* Global car ID counter */
volatile bool program_running = true;       /* Flag to control program termination */
volatile bool generation_enabled = false;   /* Flag to control car generation */

/* Program start time for clock calculations */
struct timeval start_time;

/* Mutex for thread-safe printing */
pthread_mutex_t print_mutex;

/* ============================================================================
 * UTILITY FUNCTIONS
 * ============================================================================ */

/**
 * get_elapsed_time - Calculate elapsed time since program start
 * 
 * Returns: Elapsed time in seconds as a double
 * 
 * This function is used to generate the clock value for output messages.
 */
double get_elapsed_time(void) {
    struct timeval current_time;
    if (gettimeofday(&current_time, NULL) == -1) {
        perror("gettimeofday failed");
        exit(EXIT_FAILURE);
    }
    
    double elapsed = (current_time.tv_sec - start_time.tv_sec) + 
                     (current_time.tv_usec - start_time.tv_usec) / 1000000.0;
    return elapsed;
}

/**
 * print_output - Thread-safe printing with clock timestamp
 * Uses mutex to ensure thread-safe access to stdout.
 */
void print_output(const char *message) {
    if (pthread_mutex_lock(&print_mutex) != 0) {
        perror("pthread_mutex_lock failed for print_mutex");
        exit(EXIT_FAILURE);
    }
    
    double clock_time = get_elapsed_time();
    printf("[Clock : %.3f] %s\n", clock_time, message);
    fflush(stdout);  /* Ensure immediate output */
    
    if (pthread_mutex_unlock(&print_mutex) != 0) {
        perror("pthread_mutex_unlock failed for print_mutex");
        exit(EXIT_FAILURE);
    }
}

/**
 * random_uniform_delay - Generate a random delay between 0 and MAX_CAR_ARRIVAL_DELAY
 * 
 * Returns: Random delay in seconds as a double
 * 
 * Uses uniform distribution for car arrival times.
 */
double random_uniform_delay(void) {
    return ((double)rand() / RAND_MAX) * MAX_CAR_ARRIVAL_DELAY;
}

/**
 * sleep_seconds - Sleep for a specified number of seconds (supports fractional seconds)
 * @seconds: Time to sleep in seconds
 * 
 * Uses usleep for sub-second precision.
 */
void sleep_seconds(double seconds) {
    unsigned int microseconds = (unsigned int)(seconds * 1000000);
    if (usleep(microseconds) == -1 && errno != EINTR) {
        perror("usleep failed");
        exit(EXIT_FAILURE);
    }
}

/* ============================================================================
 * CAR THREAD FUNCTION
 * ============================================================================ */

/**
 * car_thread - Thread function representing a single car
 * @arg: Pointer to the car's ID number
 * 
 * Car lifecycle:
 * 1. Wait for permission to board (sem_board)
 * 2. Board the ferry and increment counter
 * 3. If last car, signal that ferry is full (sem_full)
 * 4. Wait for permission to unboard (sem_unboard)
 * 5. Leave the ferry and decrement counter
 * 6. If last car to leave, signal that ferry is empty (sem_empty)
 */
void *car_thread(void *arg) {
    int car_id = *((int *)arg);
    free(arg);  /* Free the allocated memory for car ID */
    
    char message[100];
    
    /* ---- BOARDING PHASE ---- */
    
    /* Wait for ferry to allow boarding */
    if (sem_wait(&sem_board) == -1) {
        perror("sem_wait failed on sem_board");
        exit(EXIT_FAILURE);
    }
    
    /* Update cars_on_board counter */
    if (pthread_mutex_lock(&mutex) != 0) {
        perror("pthread_mutex_lock failed");
        exit(EXIT_FAILURE);
    }
    
    cars_on_board++;
    int current_count = cars_on_board;
    
    if (pthread_mutex_unlock(&mutex) != 0) {
        perror("pthread_mutex_unlock failed");
        exit(EXIT_FAILURE);
    }
    
    /* Print boarding message */
    snprintf(message, sizeof(message), "Car %d entered the ferry", car_id);
    print_output(message);
    
    /* If this is the last car to board, signal that ferry is full */
    if (current_count == FERRY_CAPACITY) {
        if (sem_post(&sem_full) == -1) {
            perror("sem_post failed on sem_full");
            exit(EXIT_FAILURE);
        }
    }
    
    /* ---- UNBOARDING PHASE ---- */
    
    /* Wait for ferry to allow unboarding */
    if (sem_wait(&sem_unboard) == -1) {
        perror("sem_wait failed on sem_unboard");
        exit(EXIT_FAILURE);
    }
    
    /* Update cars_on_board counter */
    if (pthread_mutex_lock(&mutex) != 0) {
        perror("pthread_mutex_lock failed");
        exit(EXIT_FAILURE);
    }
    
    cars_on_board--;
    current_count = cars_on_board;
    
    if (pthread_mutex_unlock(&mutex) != 0) {
        perror("pthread_mutex_unlock failed");
        exit(EXIT_FAILURE);
    }
    
    /* Print unboarding message */
    snprintf(message, sizeof(message), "Car %d left the ferry", car_id);
    print_output(message);
    
    /* If this is the last car to leave, signal that ferry is empty */
    if (current_count == 0) {
        if (sem_post(&sem_empty) == -1) {
            perror("sem_post failed on sem_empty");
            exit(EXIT_FAILURE);
        }
    }
    
    return NULL;
}

/* ============================================================================
 * CAR GENERATOR THREAD FUNCTION
 * ============================================================================ */

/**
 * car_generator_thread - Thread function that generates car threads
 * @arg: Unused parameter
 * 
 * This thread continuously creates new car threads with random delays
 * between arrivals. Generation is controlled by the generation_enabled flag,
 * which is set by the ferry thread.
 */
void *car_generator_thread(void *arg) {
    (void)arg;  /* Suppress unused parameter warning */
    
    while (program_running) {
        /* Wait until generation is enabled */
        if (!generation_enabled) {
            usleep(10000);  /* Sleep 10ms to avoid busy waiting */
            continue;
        }
        
        /* Generate random delay for next car arrival */
        double delay = random_uniform_delay();
        sleep_seconds(delay);
        
        /* Check if generation is still enabled after sleeping */
        if (!generation_enabled || !program_running) {
            continue;
        }
        
        /* Allocate memory for car ID (will be freed by car thread) */
        int *car_id = malloc(sizeof(int));
        if (car_id == NULL) {
            perror("malloc failed for car_id");
            exit(EXIT_FAILURE);
        }
        
        /* Assign unique car ID */
        if (pthread_mutex_lock(&mutex) != 0) {
            perror("pthread_mutex_lock failed");
            exit(EXIT_FAILURE);
        }
        car_counter++;
        *car_id = car_counter;
        if (pthread_mutex_unlock(&mutex) != 0) {
            perror("pthread_mutex_unlock failed");
            exit(EXIT_FAILURE);
        }
        
        /* Create new car thread */
        pthread_t car;
        if (pthread_create(&car, NULL, car_thread, car_id) != 0) {
            perror("pthread_create failed for car thread");
            free(car_id);
            exit(EXIT_FAILURE);
        }
        
        /* Detach car thread - it will clean up itself when done */
        if (pthread_detach(car) != 0) {
            perror("pthread_detach failed for car thread");
            exit(EXIT_FAILURE);
        }
    }
    
    return NULL;
}

/* ============================================================================
 * FERRY THREAD FUNCTION
 * ============================================================================ */

/**
 * ferry_thread - Thread function representing the ferry
 * @arg: Unused parameter
 * 
 * Ferry lifecycle (repeating):
 * 1. Arrive at dock and announce arrival (first time only, or after travel)
 * 2. Enable car generation
 * 3. Signal boarding permission for FERRY_CAPACITY cars
 * 4. Wait until ferry is full
 * 5. Disable car generation
 * 6. Leave dock and travel (3 seconds)
 * 7. Arrive at new dock and announce arrival
 * 8. Signal unboarding permission for all cars
 * 9. Wait until ferry is empty
 * 10. Repeat from step 2 (cars board at same dock)
 */
void *ferry_thread(void *arg) {
    (void)arg;  /* Suppress unused parameter warning */
    
    int i;
    
    /* Initial arrival at first dock */
    print_output("Ferry arrives to new dock");
    
    while (program_running) {
        /* Enable car generation at this dock */
        generation_enabled = true;
        
        /* Allow FERRY_CAPACITY cars to board */
        for (i = 0; i < FERRY_CAPACITY; i++) {
            if (sem_post(&sem_board) == -1) {
                perror("sem_post failed on sem_board");
                exit(EXIT_FAILURE);
            }
        }
        
        /* Wait until ferry is full (last car signals) */
        if (sem_wait(&sem_full) == -1) {
            perror("sem_wait failed on sem_full");
            exit(EXIT_FAILURE);
        }
        
        /* Disable car generation during travel */
        generation_enabled = false;
        
        /* Ferry leaves the dock */
        print_output("Ferry leaves the dock");
        
        /* Travel time to new dock */
        sleep(TRAVEL_TIME);
        
        /* Check if program should terminate */
        if (!program_running) {
            break;
        }
        
        /* Ferry arrives at new dock */
        print_output("Ferry arrives to new dock");
        
        /* Allow all cars to unboard */
        for (i = 0; i < FERRY_CAPACITY; i++) {
            if (sem_post(&sem_unboard) == -1) {
                perror("sem_post failed on sem_unboard");
                exit(EXIT_FAILURE);
            }
        }
        
        /* Wait until ferry is empty (last car signals) */
        if (sem_wait(&sem_empty) == -1) {
            perror("sem_wait failed on sem_empty");
            exit(EXIT_FAILURE);
        }
        
        /* After unloading, new cars will board at the same dock (no new arrival message) */
    }
    
    return NULL;
}

/* ============================================================================
 * INITIALIZATION AND CLEANUP FUNCTIONS
 * ============================================================================ */

/**
 * initialize_semaphores - Initialize all semaphores
 * 
 * All semaphores start at 0:
 * - sem_board: Cars wait until ferry signals boarding permission
 * - sem_full: Ferry waits until last car signals it's full
 * - sem_unboard: Cars wait until ferry signals unboarding permission
 * - sem_empty: Ferry waits until last car signals it's empty
 */
void initialize_semaphores(void) {
    if (sem_init(&sem_board, 0, 0) == -1) {
        perror("sem_init failed for sem_board");
        exit(EXIT_FAILURE);
    }
    
    if (sem_init(&sem_full, 0, 0) == -1) {
        perror("sem_init failed for sem_full");
        exit(EXIT_FAILURE);
    }
    
    if (sem_init(&sem_unboard, 0, 0) == -1) {
        perror("sem_init failed for sem_unboard");
        exit(EXIT_FAILURE);
    }
    
    if (sem_init(&sem_empty, 0, 0) == -1) {
        perror("sem_init failed for sem_empty");
        exit(EXIT_FAILURE);
    }
}

/**
 * initialize_mutexes - Initialize all mutexes
 */
void initialize_mutexes(void) {
    if (pthread_mutex_init(&mutex, NULL) != 0) {
        perror("pthread_mutex_init failed for mutex");
        exit(EXIT_FAILURE);
    }
    
    if (pthread_mutex_init(&print_mutex, NULL) != 0) {
        perror("pthread_mutex_init failed for print_mutex");
        exit(EXIT_FAILURE);
    }
}

/**
 * cleanup_semaphores - Destroy all semaphores
 */
void cleanup_semaphores(void) {
    sem_destroy(&sem_board);
    sem_destroy(&sem_full);
    sem_destroy(&sem_unboard);
    sem_destroy(&sem_empty);
}

/**
 * cleanup_mutexes - Destroy all mutexes
 */
void cleanup_mutexes(void) {
    pthread_mutex_destroy(&mutex);
    pthread_mutex_destroy(&print_mutex);
}

/* ============================================================================
 * MAIN FUNCTION
 * ============================================================================ */

/**
 * main - Entry point of the Ferry Crossing program
 * 
 * Initializes synchronization primitives, starts the ferry and car generator
 * threads, runs for PROGRAM_DURATION seconds, then performs cleanup.
 */
int main(void) {
    pthread_t ferry;
    pthread_t generator;
    
    /* Seed random number generator with current time */
    srand((unsigned int)time(NULL));
    
    /* Record program start time */
    if (gettimeofday(&start_time, NULL) == -1) {
        perror("gettimeofday failed");
        exit(EXIT_FAILURE);
    }
    
    /* Initialize synchronization primitives */
    initialize_semaphores();
    initialize_mutexes();
    
    /* Create ferry thread */
    if (pthread_create(&ferry, NULL, ferry_thread, NULL) != 0) {
        perror("pthread_create failed for ferry thread");
        exit(EXIT_FAILURE);
    }
    
    /* Create car generator thread */
    if (pthread_create(&generator, NULL, car_generator_thread, NULL) != 0) {
        perror("pthread_create failed for car generator thread");
        exit(EXIT_FAILURE);
    }
    
    /* Run for the specified duration */
    sleep(PROGRAM_DURATION);
    
    /* Signal threads to terminate */
    program_running = false;
    generation_enabled = false;
    
    /* 
     * Post to semaphores to unblock any waiting threads
     * This allows threads to check program_running and exit gracefully
     */
    sem_post(&sem_board);
    sem_post(&sem_full);
    sem_post(&sem_unboard);
    sem_post(&sem_empty);
    
    /* Wait for threads to finish (with timeout behavior via detach) */
    /* Note: In a production system, we might want more graceful shutdown */
    pthread_cancel(ferry);
    pthread_cancel(generator);
    
    /* Brief delay to allow threads to clean up */
    usleep(100000);
    
    /* Cleanup synchronization primitives */
    cleanup_semaphores();
    cleanup_mutexes();
    
    return EXIT_SUCCESS;
}

