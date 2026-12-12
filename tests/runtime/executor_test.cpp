#include <atomic>
#include <chrono>
#include <cstddef>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "scheduler/executor.h"

using scheduler::execute;
using scheduler::Task;
using scheduler::TaskGraph;
using scheduler::TaskResult;
using scheduler::ThreadPool;

TEST(ExecutorTest, TaskStartsOnlyAfterItsDependenciesFinish) {
    std::mutex mutex;
    std::set<std::string> finished;
    std::vector<std::string> violations;

    TaskGraph graph;
    auto add = [&](std::string id, std::vector<std::string> dependencies) {
        graph.add_task(Task{id, dependencies, [&, id, dependencies] {
            {
                std::lock_guard<std::mutex> lock(mutex);
                for (const auto& dependency : dependencies) {
                    if (finished.count(dependency) == 0) {
                        violations.push_back(id + " started before " + dependency);
                    }
                }
            }
            // Gives an early start time to show.
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            std::lock_guard<std::mutex> lock(mutex);
            finished.insert(id);
            return true;
        }});
    };
    add("A", {});
    add("B", {"A"});
    add("C", {"A"});
    add("D", {"B", "C"});
    add("E", {"D"});

    ThreadPool pool(4);
    const auto results = execute(graph, pool);

    EXPECT_TRUE(violations.empty()) << violations.front();
    EXPECT_EQ(results.size(), 5u);
    for (const auto& [id, result] : results) {
        EXPECT_EQ(result, TaskResult::Succeeded) << id;
    }
}

TEST(ExecutorTest, FailedTaskCausesDependentsToBeSkipped) {
    std::mutex mutex;
    std::set<std::string> ran;

    TaskGraph graph;
    auto add = [&](std::string id, std::vector<std::string> dependencies, bool succeeds) {
        graph.add_task(Task{id, dependencies, [&, id, succeeds] {
            std::lock_guard<std::mutex> lock(mutex);
            ran.insert(id);
            return succeeds;
        }});
    };
    add("A", {}, true);
    add("B", {"A"}, false);  // Fails.
    add("C", {"B"}, true);   // Depends on the failed task.
    add("D", {"C"}, true);   // Depends on a skipped task.
    add("E", {"A"}, true);   // Not affected.
    add("F", {}, true);      // Not affected.

    ThreadPool pool(4);
    const auto results = execute(graph, pool);

    const std::map<std::string, TaskResult> expected{
        {"A", TaskResult::Succeeded}, {"B", TaskResult::Failed},
        {"C", TaskResult::Skipped},   {"D", TaskResult::Skipped},
        {"E", TaskResult::Succeeded}, {"F", TaskResult::Succeeded},
    };
    EXPECT_EQ(results, expected);
    EXPECT_EQ(ran, (std::set<std::string>{"A", "B", "E", "F"}));
}

// A race condition fails some runs but not all, so the graph runs many times.
TEST(ExecutorTest, StressManyTasksManyRuns) {
    constexpr int kTasks = 300;
    constexpr int kRuns = 50;

    ThreadPool pool(4);
    for (int run = 0; run < kRuns; ++run) {
        auto done = std::make_unique<std::atomic<bool>[]>(kTasks);
        std::atomic<int> violations{0};
        std::atomic<int> completed{0};

        // Task i depends on tasks i / 2 and i / 3, which are always lower.
        TaskGraph graph;
        for (int i = 0; i < kTasks; ++i) {
            std::vector<int> dependencies;
            if (i > 0) {
                dependencies.push_back(i / 2);
                if (i / 3 != i / 2) {
                    dependencies.push_back(i / 3);
                }
            }
            std::vector<std::string> dependency_ids;
            for (int dependency : dependencies) {
                dependency_ids.push_back(std::to_string(dependency));
            }
            graph.add_task(Task{std::to_string(i), dependency_ids, [&, i, dependencies] {
                for (int dependency : dependencies) {
                    if (!done[dependency]) {
                        ++violations;
                    }
                }
                ++completed;
                done[i] = true;
                return true;
            }});
        }

        const auto results = execute(graph, pool);

        ASSERT_EQ(violations.load(), 0) << "run " << run;
        ASSERT_EQ(completed.load(), kTasks) << "run " << run;
        ASSERT_EQ(results.size(), static_cast<std::size_t>(kTasks)) << "run " << run;
        for (const auto& [id, result] : results) {
            ASSERT_EQ(result, TaskResult::Succeeded) << "run " << run << ", task " << id;
        }
    }
}
