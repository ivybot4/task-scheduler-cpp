#pragma once

#include <map>
#include <string>
#include <vector>

#include "scheduler/task.h"

namespace scheduler {

class TaskGraph {
public:
    // Throws std::invalid_argument if a task with the same ID exists.
    void add_task(Task task);

    // Returns the task IDs in execution order. Each task comes after all of
    // its dependencies. When several tasks are ready, the lowest ID comes first.
    // Throws std::invalid_argument if a dependency ID is unknown.
    // Throws std::runtime_error if the dependencies contain a cycle.
    std::vector<std::string> execution_order() const;

    // Throws std::out_of_range if the ID is unknown.
    const Task& task(const std::string& id) const;

private:
    std::map<std::string, Task> tasks_;
};

}  // namespace scheduler
