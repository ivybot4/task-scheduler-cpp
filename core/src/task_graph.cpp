#include "scheduler/task_graph.h"

#include <cstddef>
#include <set>
#include <stdexcept>
#include <utility>

namespace scheduler {

void TaskGraph::add_task(Task task) {
    if (tasks_.count(task.id) > 0) {
        throw std::invalid_argument("duplicate task ID: " + task.id);
    }
    const std::string id = task.id;
    tasks_.emplace(id, std::move(task));
}

std::vector<std::string> TaskGraph::execution_order() const {
    // For each task: how many dependencies are not done yet,
    // and which tasks depend on it.
    std::map<std::string, std::size_t> remaining;
    std::map<std::string, std::vector<std::string>> dependents;

    for (const auto& [id, task] : tasks_) {
        remaining[id] = task.dependencies.size();
        for (const auto& dependency : task.dependencies) {
            if (tasks_.count(dependency) == 0) {
                throw std::invalid_argument("task " + id + " depends on unknown task " + dependency);
            }
            dependents[dependency].push_back(id);
        }
    }

    // Kahn's algorithm. The set keeps the ready tasks sorted,
    // so the lowest ID is always taken first.
    std::set<std::string> ready;
    for (const auto& [id, count] : remaining) {
        if (count == 0) {
            ready.insert(id);
        }
    }

    std::vector<std::string> order;
    while (!ready.empty()) {
        const std::string id = *ready.begin();
        ready.erase(ready.begin());
        order.push_back(id);

        for (const auto& dependent : dependents[id]) {
            if (--remaining[dependent] == 0) {
                ready.insert(dependent);
            }
        }
    }

    // A task that depends on itself is a cycle.
    for (const auto& [id, task] : tasks_) {
        for (const auto& dependency : task.dependencies) {
            if (dependency == id) {
                throw std::runtime_error("the task dependencies contain a cycle");
            }
        }
    }
    return order;
}

const Task& TaskGraph::task(const std::string& id) const {
    return tasks_.at(id);
}

}  // namespace scheduler
