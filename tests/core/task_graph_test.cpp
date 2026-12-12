#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "scheduler/task_graph.h"

using scheduler::Task;
using scheduler::TaskGraph;

namespace {

Task make_task(std::string id, std::vector<std::string> dependencies = {}) {
    return Task{std::move(id), std::move(dependencies), [] { return true; }};
}

}  // namespace

TEST(TaskGraphTest, SingleTask) {
    TaskGraph graph;
    graph.add_task(make_task("A"));

    EXPECT_EQ(graph.execution_order(), (std::vector<std::string>{"A"}));
}

TEST(TaskGraphTest, LinearChain) {
    TaskGraph graph;
    graph.add_task(make_task("A"));
    graph.add_task(make_task("B", {"A"}));
    graph.add_task(make_task("C", {"B"}));

    EXPECT_EQ(graph.execution_order(), (std::vector<std::string>{"A", "B", "C"}));
}

TEST(TaskGraphTest, Diamond) {
    TaskGraph graph;
    graph.add_task(make_task("A"));
    graph.add_task(make_task("B", {"A"}));
    graph.add_task(make_task("C", {"A"}));
    graph.add_task(make_task("D", {"B", "C"}));

    EXPECT_EQ(graph.execution_order(), (std::vector<std::string>{"A", "B", "C", "D"}));
}

// Tasks are added in reverse order. B becomes ready after A, while Z is ready
// from the start: B still comes before Z because its ID is lower.
TEST(TaskGraphTest, OrdersReadyTasksById) {
    TaskGraph graph;
    graph.add_task(make_task("Z"));
    graph.add_task(make_task("B", {"A"}));
    graph.add_task(make_task("A"));

    EXPECT_EQ(graph.execution_order(), (std::vector<std::string>{"A", "B", "Z"}));
}

TEST(TaskGraphTest, RejectsDuplicateId) {
    TaskGraph graph;
    graph.add_task(make_task("A"));

    EXPECT_THROW(graph.add_task(make_task("A")), std::invalid_argument);
}

TEST(TaskGraphTest, RejectsUnknownDependency) {
    TaskGraph graph;
    graph.add_task(make_task("A", {"missing"}));

    EXPECT_THROW(graph.execution_order(), std::invalid_argument);
}

TEST(TaskGraphTest, DetectsSelfCycle) {
    TaskGraph graph;
    graph.add_task(make_task("A", {"A"}));

    EXPECT_THROW(graph.execution_order(), std::runtime_error);
}

TEST(TaskGraphTest, DetectsCycleOfThree) {
    TaskGraph graph;
    graph.add_task(make_task("A", {"C"}));
    graph.add_task(make_task("B", {"A"}));
    graph.add_task(make_task("C", {"B"}));

    EXPECT_THROW(graph.execution_order(), std::runtime_error);
}
