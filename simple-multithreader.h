#include <iostream>
#include <functional>
#include <pthread.h>
#include <chrono>
#include <stdexcept>
#include <vector>
#include <climits>

/* Information given to each thread. */
struct ThreadInfo {
    std::function<void(long long)> *lambda;
    long long start;
    long long end;
    pthread_t thread;
    bool failed;
};

/* Each thread runs the iterations assigned to it. */
inline void *thread_function(void *arg)
{
    ThreadInfo *info = (ThreadInfo *)arg;

    try {
        for (long long i = info->start; i < info->end; i++) {
            (*(info->lambda))(i);
        }
    }
    catch (...) {
        info->failed = true;
    }

    return NULL;
}

/* Common function used by both versions of parallel_for. */
inline void execute(long long low, long long high, std::function<void(long long)> &lambda, int numThreads)
{
    if (numThreads <= 0) {
        throw std::invalid_argument("Number of threads must be greater than zero");
    }
    if (high < low) {
        throw std::invalid_argument("Invalid loop bounds");
    }
    long long total = high - low;
    long long part = total / numThreads;
    long long extra = total % numThreads;
    /* One entry for each requested thread, including the calling thread. */
    std::vector<ThreadInfo> info(numThreads);
    long long current = low;
    for (int i = 0; i < numThreads; i++) {
        long long count = part;
        if (i < extra) {
            count++;
        }
        info[i].lambda = &lambda;
        info[i].start = current;
        info[i].end = current + count;
        info[i].failed = false;
        current = info[i].end;
    }
    /* Create all threads except the calling thread. */
    int created = 0;
    for (int i = 0; i < numThreads - 1; i++) {
        if (pthread_create(&info[i].thread, NULL, thread_function, &info[i]) != 0) {
            /* Join the threads that were created successfully. */
            for (int j = 0; j < created; j++) {
                pthread_join(info[j].thread, NULL);
            }
            throw std::runtime_error("Could not create a thread");
        }
        created++;
    }
    /* The calling thread handles the last part of the work. */
    thread_function(&info[numThreads - 1]);
    /* Wait for all created threads to finish. */
    int joinError = 0;
    for (int i = 0; i < created; i++) {
        if (pthread_join(info[i].thread, NULL) != 0) {
            joinError = 1;
        }
    }
    if (joinError) {
        throw std::runtime_error("Could not join a thread");
    }
    for (int i = 0; i < numThreads; i++) {
        if (info[i].failed) {
            throw std::runtime_error("The loop function failed");
        }
    }
}

/* Print the time taken by one parallel_for call. */
inline void print_execution_time(std::chrono::steady_clock::time_point start)
{
    std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - start;
    std::cout << "SimpleMultithreader: Total execution time: " << elapsed.count() << " ms" << std::endl;
}

/* One-dimensional parallel_for. The loop runs from low to high - 1. */
inline void parallel_for(int low, int high, std::function<void(int)> &&lambda, int numThreads)
{
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    try {
        std::function<void(long long)> task = [lambda](long long i) {
            lambda((int)i);
        };
        execute(low, high, task, numThreads);
    }
    catch (...) {
        print_execution_time(start);
        throw;
    }
    print_execution_time(start);
}

/* Two-dimensional parallel_for. Both loop ranges end before high1/high2. */
inline void parallel_for(int low1, int high1, int low2, int high2, std::function<void(int, int)> &&lambda, int numThreads)
{
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    try {
        if (high1 < low1 || high2 < low2) {
            throw std::invalid_argument("Invalid two-dimensional loop bounds");
        }
        long long rows = (long long)high1 - low1;
        long long columns = (long long)high2 - low2;
        /* Check before multiplying the two loop sizes. */
        if (rows != 0 && columns > LLONG_MAX / rows) {
            throw std::overflow_error("Two-dimensional loop is too large");
        }
        std::function<void(long long)> task = [=](long long index) {
            int i = (int)((long long)low1 + index / columns);
            int j = (int)((long long)low2 + index % columns);

            lambda(i, j);
        };
        execute(0, rows * columns, task, numThreads);
    }
    catch (...) {
        print_execution_time(start);
        throw;
    }
    print_execution_time(start);
}
