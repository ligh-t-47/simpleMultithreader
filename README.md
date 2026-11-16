# SimpleMultithreader : Design Document

## 1. Overview
In this assignment, we implemented SimpleMultithreader in C++11 using POSIX Pthreads. It provides two `parallel_for()` functions that allow a programmer to execute one-dimensional and two-dimensional loop iterations in parallel. The implementation is written in a header file and uses C++11 lambda expressions through `std::function`. It creates new Pthreads for every call and does not use `std::thread`, `std::async`, or a thread pool.



## 2. Working of SimpleMultithreader
1. The programmer includes `simple-multithreader.h` and calls one of the two `parallel_for()` functions with the loop bounds, a lambda function, and the requested number of threads.
2. The `parallel_for()` function records its starting time and creates a task that can be used by the common `execute()` function.
3. `execute()` checks that the number of threads is positive and that the loop bounds are valid. It divides the iteration range into nearly equal parts. If the range cannot be divided equally, the first few threads receive one extra iteration.
4. The requested thread count includes the calling thread. Therefore, the implementation creates `numThreads - 1` Pthreads and uses the calling thread for the last part.
5. Each Pthread starts at `thread_function()` and executes the iterations assigned to it.
6. The calling thread also executes its assigned iterations. After that, it waits for all created Pthreads using `pthread_join()`.
7. A new set of Pthreads is created for every `parallel_for()` call. The threads finish before the call returns, and the total execution time is printed.

For the two-dimensional version, the outer and inner loop ranges are converted into one flattened range. Each flattened index is converted back into its corresponding `(i, j)` pair before the user's lambda is called. This allows both APIs to use the same thread creation and work-distribution code.



## 3. Data Structures and Functions
- `ThreadInfo`: stores the lambda function, the start and end indices assigned to a thread, its Pthread ID, and a flag for a failed loop function.
- `thread_function()`: Pthread entry point. It runs the loop iterations assigned to the thread and records if the loop function fails.
- `execute()`: common implementation used by both APIs. It checks the inputs, divides the work, creates Pthreads, runs the calling thread's part, and joins the workers.
- `print_execution_time()`: calculates and prints the elapsed time of a `parallel_for()` call in milliseconds.
- One-dimensional `parallel_for()`: accepts `std::function<void(int)>` and invokes it for every index in `[low, high)`.
- Two-dimensional `parallel_for()`: accepts `std::function<void(int, int)>` and invokes it for every pair in `[low1, high1) x [low2, high2)`.



## 4. Error Handling
1. A non-positive thread count is rejected.
2. Loop bounds are checked to ensure that the upper bound is not smaller than the lower bound.
3. The two-dimensional iteration count is checked for multiplication overflow before the flattened range is created.
4. The thread information is stored in a `std::vector`, which manages its memory automatically.
5. Pthread creation and joining are checked. If Pthread creation fails, the workers that were already created are joined before an error is reported.
6. If a loop function throws an exception, the thread records a failure and the calling function reports it after all threads have finished.
7. The execution-time output is printed even when a `parallel_for()` call reports an error.



## 5. How to Build and Run
From the main project directory, run:
```bash
make clean
make
```
Then run the executables with the required arguments.


## 6. Group Contributions
2. Deepak Kumar 2025168: Did the two-dimensional `parallel_for()` implementation, Pthread management, error handling, matrix testing, and integration.
1. Ansh Dalal 2025080: Did the one-dimensional `parallel_for()` implementation, input validation, vector testing, and integration.



## 7. Private GitHub Repository
- Github Repo - https://github.com/ligh-t-47/simpleMultithreader


## 8. AI Usage
1. We used AI to increase our understanding of the assignment requirements and the concepts involved in implementing SimpleMultithreader using Pthreads.
2. We used AI to learn and understand the C++11 features and Pthread functions used in the implementation, including `std::function`, `pthread_create()`, and `pthread_join()`.
3. We used AI for guidance in understanding errors, reviewing edge cases, debugging the implementation, and preparing the documentation.
