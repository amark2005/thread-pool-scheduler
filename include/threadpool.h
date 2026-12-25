#ifndef THREADPOOL_H
#define THREADPOOL_H

#include <thread>
#include <etl/vector.h>
#include <etl/priority_queue.h>
#include <etl/mutex.h>
#include <etl/inplace_function.h>
#include <etl/atomic.h>

#ifndef THREADPOOL_MAX_THREADS
#define THREADPOOL_MAX_THREADS 16
#endif

#ifndef THREADPOOL_MAX_TASKS
#define THREADPOOL_MAX_TASKS 64
#endif

#ifndef THREADPOOL_MAX_TASK_SIZE
#define THREADPOOL_MAX_TASK_SIZE 32
#endif

struct Task {

    int priority;

    etl::inplace_function<void(), THREADPOOL_MAX_TASK_SIZE> func;

    bool operator<(const Task &other) const {

        return priority < other.priority;

    }

};

class ThreadPool {

public:

    ThreadPool(size_t threads);

    void enqueue(etl::inplace_function<void(), THREADPOOL_MAX_TASK_SIZE> task, int priority = 0);

    ~ThreadPool();

private:

    etl::vector<std::thread, THREADPOOL_MAX_THREADS> workers;

    etl::priority_queue<Task, THREADPOOL_MAX_TASKS> tasks;

    etl::mutex queue_mutex;

    etl::atomic<bool> stop;

    etl::atomic<size_t> pending_tasks;

    etl::atomic<int> tasks_completed;

};

#endif
