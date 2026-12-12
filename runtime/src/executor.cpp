#include "scheduler/executor.h"

#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <set>
#include <vector>

namespace scheduler {

namespace {

// The shared state of one execute call. All fields are protected by mutex.
class Run {
public:
    Run(const TaskGraph& graph, ThreadPool& pool) : graph_(graph), pool_(pool) {}

    std::map<std::string, TaskResult> execute() {
        // Validates the graph: throws for unknown dependencies and cycles.
        const std::vector<std::string> ids = graph_.execution_order();

        std::unique_lock<std::mutex> lock(mutex_);
        for (const auto& id : ids) {
            const Task& task = graph_.task(id);
            remaining_[id] = task.dependencies.size();
            for (const auto& dependency : task.dependencies) {
                dependents_[dependency].push_back(id);
            }
        }
        // Collect the ready tasks before any start: start can call finish,
        // which changes remaining_.
        std::vector<std::string> ready;
        for (const auto& id : ids) {
            if (remaining_[id] == 0) {
                ready.push_back(id);
            }
        }
        for (const auto& id : ready) {
            start(id);
        }

        done_.wait(lock, [&] { return results_.size() == ids.size(); });
        return results_;
    }

private:
    // Called with mutex locked. If the pool is shut down, the task fails,
    // so that execute does not wait forever.
    void start(const std::string& id) {
        const bool submitted = pool_.submit([this, id] {
            bool succeeded = false;
            try {
                succeeded = graph_.task(id).work();
            } catch (...) {
                succeeded = false;
            }

            std::lock_guard<std::mutex> lock(mutex_);
            finish(id, succeeded ? TaskResult::Succeeded : TaskResult::Failed);
        });
        if (!submitted) {
            finish(id, TaskResult::Failed);
        }
    }

    // Called with mutex locked. Records the result, then starts or skips
    // each dependent whose dependencies are now all finished.
    void finish(const std::string& id, TaskResult result) {
        results_[id] = result;

        for (const auto& dependent : dependents_[id]) {
            if (result != TaskResult::Succeeded) {
                blocked_.insert(dependent);
            }
            if (--remaining_[dependent] == 0) {
                if (blocked_.count(dependent) > 0) {
                    finish(dependent, TaskResult::Skipped);
                } else {
                    start(dependent);
                }
            }
        }

        // Notify while the mutex is locked: execute cannot return, and destroy
        // this object, before the worker thread is done with it.
        done_.notify_all();
    }

    const TaskGraph& graph_;
    ThreadPool& pool_;

    std::mutex mutex_;
    std::condition_variable done_;
    std::map<std::string, std::size_t> remaining_;
    std::map<std::string, std::vector<std::string>> dependents_;
    std::set<std::string> blocked_;
    std::map<std::string, TaskResult> results_;
};

}  // namespace

std::map<std::string, TaskResult> execute(const TaskGraph& graph, ThreadPool& pool) {
    Run run(graph, pool);
    return run.execute();
}

}  // namespace scheduler
