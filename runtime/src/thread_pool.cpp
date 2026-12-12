#include "scheduler/thread_pool.h"

#include <stdexcept>
#include <utility>

namespace scheduler {

ThreadPool::ThreadPool(std::size_t thread_count) {
    if (thread_count == 0) {
        throw std::invalid_argument("a thread pool needs at least one thread");
    }
    for (std::size_t i = 0; i < thread_count; ++i) {
        workers_.emplace_back([this] { worker_loop(); });
    }
}

ThreadPool::~ThreadPool() {
    shutdown();
}

bool ThreadPool::submit(std::function<void()> job) {
    return jobs_.push(std::move(job));
}

void ThreadPool::shutdown() {
    jobs_.close();
    for (auto& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

void ThreadPool::worker_loop() {
    // pop returns no job only when the queue is closed and empty.
    while (auto job = jobs_.pop()) {
        (*job)();
    }
}

}  // namespace scheduler
