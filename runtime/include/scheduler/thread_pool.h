#pragma once

#include <cstddef>
#include <functional>
#include <thread>
#include <vector>

#include "scheduler/thread_safe_queue.h"

namespace scheduler {

class ThreadPool {
public:
    // Throws std::invalid_argument if thread_count is 0.
    explicit ThreadPool(std::size_t thread_count);
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    // Returns false, and drops the job, if the pool is shut down.
    bool submit(std::function<void()> job);

    // Finishes the jobs in the queue, then joins all threads.
    // A second call has no effect.
    void shutdown();

private:
    void worker_loop();

    ThreadSafeQueue<std::function<void()>> jobs_;
    std::vector<std::thread> workers_;
};

}  // namespace scheduler
