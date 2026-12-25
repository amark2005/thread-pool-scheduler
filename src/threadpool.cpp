#include "../include/threadpool.h"
#include <etl/chrono.h>
#include <etl/print.h>
#include <etl/utility.h>

#include <stdio.h>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <time.h>
#endif

extern "C" etl::chrono::high_resolution_clock::rep etl_get_high_resolution_clock() {
#if defined(_WIN32)
    LARGE_INTEGER freq, count;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&count);
    long long secs = count.QuadPart / freq.QuadPart;
    long long rem = count.QuadPart % freq.QuadPart;
    return static_cast<etl::chrono::high_resolution_clock::rep>(
        secs * 1000000000LL + (rem * 1000000000LL) / freq.QuadPart);
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<etl::chrono::high_resolution_clock::rep>(ts.tv_sec) * 1000000000LL +
           static_cast<etl::chrono::high_resolution_clock::rep>(ts.tv_nsec);
#endif
}

extern "C" void etl_putchar(int c) {
    putchar(c);
}

namespace {

etl::mutex print_mutex;

class ScopedLock {
public:
    explicit ScopedLock(etl::mutex &m) : mutex_(m) { mutex_.lock(); }
    ~ScopedLock() { mutex_.unlock(); }

    ScopedLock(const ScopedLock &) = delete;
    ScopedLock &operator=(const ScopedLock &) = delete;

private:
    etl::mutex &mutex_;
};

} // namespace

ThreadPool::ThreadPool(size_t threads)
    : stop(false), pending_tasks(0), tasks_completed(0) {

    size_t count = threads < THREADPOOL_MAX_THREADS ? threads : THREADPOOL_MAX_THREADS;

    for (size_t i = 0; i < count; ++i) {

        workers.emplace_back([this] {

            while (true) {

                Task task;

                while (!stop.load() && pending_tasks.load() == 0) {
                    std::this_thread::yield();
                }

                {
                    ScopedLock lock(queue_mutex);

                    if (stop.load() && tasks.empty())
                        return;

                    if (tasks.empty())
                        continue;

                    task = tasks.top();
                    tasks.pop();
                    pending_tasks.fetch_sub(1);
                }

               // auto start = etl::chrono::high_resolution_clock::now();

                task.func();

               // auto end = etl::chrono::high_resolution_clock::now();

                //auto duration =
                 //   etl::chrono::duration_cast<etl::chrono::microseconds>(end - start);

                {
                    ScopedLock lock(print_mutex);
                    //etl::println("Task completed in {} us", duration.count());
                }

                tasks_completed++;

            }

        });

    }

}

void ThreadPool::enqueue(etl::inplace_function<void(), THREADPOOL_MAX_TASK_SIZE> task, int priority) {

    while (true) {

        {
            ScopedLock lock(queue_mutex);

            if (stop.load())
                return;

            if (!tasks.full()) {
                tasks.push(Task{priority, etl::move(task)});
                pending_tasks.fetch_add(1);
                return;
            }
        }

        std::this_thread::yield();

    }

}

ThreadPool::~ThreadPool() {

    {
        ScopedLock lock(queue_mutex);
        stop.store(true);
    }

    for (std::thread &worker : workers) {
        if (worker.joinable())
            worker.join();
    }

    {
        ScopedLock lock(print_mutex);
        etl::println("Total tasks executed: {}", tasks_completed.load());
    }

}
