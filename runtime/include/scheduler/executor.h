#pragma once

#include <map>
#include <string>

#include "scheduler/task_graph.h"
#include "scheduler/thread_pool.h"

namespace scheduler {

enum class TaskResult { Succeeded, Failed, Skipped };

// Runs all tasks of the graph on the pool and waits until all are finished.
// A task starts only after all its dependencies succeed. Independent tasks run
// in parallel. A task whose work returns false or throws has failed. If any
// dependency fails or is skipped, the task is skipped and does not run.
// If the pool is shut down, the tasks that cannot start fail.
// Throws the same errors as TaskGraph::execution_order.
std::map<std::string, TaskResult> execute(const TaskGraph& graph, ThreadPool& pool);

}  // namespace scheduler
