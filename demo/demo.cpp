// Runs a small build-pipeline graph on 4 threads and writes a trace file.
// Open the file at https://ui.perfetto.dev to see the timeline.
// Usage: scheduler_demo [output-file]   (default: trace.json)

#include <chrono>
#include <cstdio>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "scheduler/executor.h"

using scheduler::execute;
using scheduler::Task;
using scheduler::TaskGraph;
using scheduler::TaskResult;
using scheduler::ThreadPool;

namespace {

struct Spec {
    std::string id;
    std::vector<std::string> dependencies;
    int milliseconds;
    bool succeeds;
};

const std::vector<Spec> kPipeline = {
    {"checkout", {}, 300, true},
    {"configure", {"checkout"}, 400, true},
    {"lint", {"checkout"}, 600, true},
    {"docs", {"checkout"}, 1200, true},
    {"compile_core", {"configure"}, 900, true},
    {"compile_runtime", {"configure"}, 1100, true},
    {"compile_tests", {"configure"}, 800, true},
    {"link_core", {"compile_core"}, 300, true},
    {"link_runtime", {"compile_runtime", "link_core"}, 300, true},
    {"link_tests", {"compile_tests", "link_runtime"}, 400, true},
    {"unit_tests", {"link_tests"}, 700, true},
    {"integration_tests", {"link_tests"}, 900, false},  // Fails.
    {"package", {"unit_tests", "integration_tests"}, 400, true},
    {"publish", {"package", "docs"}, 300, true},
};

struct Event {
    std::string name;
    int thread;  // 1..4 for workers, 5 for the "skipped" row.
    long long start_us;
    long long duration_us;
};

const auto kStart = std::chrono::steady_clock::now();

long long now_us() {
    return std::chrono::duration_cast<std::chrono::microseconds>(
               std::chrono::steady_clock::now() - kStart)
        .count();
}

std::mutex events_mutex;
std::vector<Event> events;
std::map<std::thread::id, int> worker_numbers;

void record(const std::string& name, long long start_us, long long end_us) {
    std::lock_guard<std::mutex> lock(events_mutex);
    auto [it, inserted] = worker_numbers.try_emplace(
        std::this_thread::get_id(), static_cast<int>(worker_numbers.size()) + 1);
    events.push_back({name, it->second, start_us, end_us - start_us});
}

// Chrome trace event format: "X" is a bar, "M" names a row.
void write_trace(const std::string& path, int workers) {
    std::ofstream out(path);
    out << "{\"traceEvents\":[\n";
    out << "{\"ph\":\"M\",\"pid\":100,\"name\":\"process_name\",\"args\":{\"name\":\"task scheduler\"}}";
    for (int t = 1; t <= workers; ++t) {
        out << ",\n{\"ph\":\"M\",\"pid\":100,\"tid\":" << t
            << ",\"name\":\"thread_name\",\"args\":{\"name\":\"worker " << t << "\"}}";
    }
    out << ",\n{\"ph\":\"M\",\"pid\":100,\"tid\":" << workers + 1 << ",\"name\":\"thread_name\","
           "\"args\":{\"name\":\"skipped (did not run)\"}}";
    for (const auto& e : events) {
        out << ",\n{\"ph\":\"X\",\"pid\":100,\"tid\":" << e.thread << ",\"name\":\"" << e.name
            << "\",\"ts\":" << e.start_us << ",\"dur\":" << e.duration_us << "}";
    }
    out << "\n]}\n";
}

const char* to_text(TaskResult result) {
    switch (result) {
        case TaskResult::Succeeded: return "succeeded";
        case TaskResult::Failed: return "FAILED";
        case TaskResult::Skipped: return "skipped";
    }
    return "";
}

}  // namespace

int main(int argc, char** argv) {
    const std::string path = argc > 1 ? argv[1] : "trace.json";
    constexpr int kWorkers = 4;

    TaskGraph graph;
    for (const auto& spec : kPipeline) {
        graph.add_task(Task{spec.id, spec.dependencies, [spec] {
            const long long start = now_us();
            std::this_thread::sleep_for(std::chrono::milliseconds(spec.milliseconds));
            record(spec.succeeds ? spec.id : spec.id + " (FAILED)", start, now_us());
            return spec.succeeds;
        }});
    }

    ThreadPool pool(kWorkers);
    const auto results = execute(graph, pool);

    // Skipped tasks never run, so show them as short bars after the run.
    long long at = now_us();
    for (const auto& [id, result] : results) {
        if (result == TaskResult::Skipped) {
            events.push_back({id + " (skipped)", kWorkers + 1, at, 200000});
            at += 200000;
        }
    }

    for (const auto& spec : kPipeline) {
        std::printf("%-18s %s\n", spec.id.c_str(), to_text(results.at(spec.id)));
    }
    write_trace(path, kWorkers);
    std::printf("\nWrote %s. Open it at https://ui.perfetto.dev\n", path.c_str());
}
