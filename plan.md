# Plan: Task Scheduler in C++ (Development Repository)

## Purpose

This repository is the development test bench for an AI build-and-test triage agent. The agent must diagnose and repair build failures, test failures, flaky tests, and hangs in this code.

The resume value is in the agent and its evaluation, not in this repository. A tutorial-level scheduler is enough.

Later, the agent is tested on a held-out open-source C++ repository, with no changes to its prompts or tools.

## Goal

Build a small, correct, and stable task scheduler in C++ with CMake and GoogleTest. Then prepare a catalog of known bugs for the agent.

## Scope

- A task graph with dependencies
- Cycle detection and a deterministic execution order
- A thread-safe queue, a thread pool, and an executor that runs the graph in parallel
- A GoogleTest suite with a timeout on each test
- A Docker build environment and shell scripts for build and test
- A catalog of about 10 known bugs

## Out of scope

- Priorities
- Cancellation, retries, and timeouts for each task
- Caching and incremental runs
- A command-line tool

## Technology

- C++17
- CMake and Ninja, Debug build type (keep it fixed: it changes thread timing, so it changes the failure rate of the flaky bugs)
- GoogleTest, installed in the Docker image (CMake must not download it, because the agent sandbox has no network access)
- Compiler warnings: `-Wall -Wextra`

## Learning resources

- Thread pool: a thread pool tutorial video, such as the one from CppNuts on YouTube
- CMake and GoogleTest: the official GoogleTest CMake quickstart (replace the download step with the GoogleTest in the Docker image)

Follow the tutorials to learn. Then write the code yourself. You must be able to explain every line.

## Repository layout

```
task-scheduler/
├── CMakeLists.txt
├── Dockerfile
├── README.md
├── plan.md
├── scripts/
│   ├── build.sh
│   └── test.sh
├── core/
│   ├── CMakeLists.txt
│   ├── include/scheduler/   (task, task graph)
│   └── src/
├── runtime/
│   ├── CMakeLists.txt
│   ├── include/scheduler/   (thread-safe queue, thread pool, executor)
│   └── src/
├── tests/
│   ├── CMakeLists.txt
│   ├── core/
│   └── runtime/
└── bugs/
    ├── catalog.md
    └── patches/
```

## CMake targets

| Target | Type | Depends on | Content |
|---|---|---|---|
| `scheduler_core` | Static library | None | Task, task graph, execution order, cycle detection. No threads. |
| `scheduler_runtime` | Static library | `scheduler_core` | Thread-safe queue, thread pool, executor |
| `scheduler_tests` | Executable | Both libraries, GoogleTest | All tests |

Two library targets are necessary. They make linker and CMake configuration bugs possible.

## Components

### Task (core)

- An ID (text), a list of dependency IDs, and a work function
- The work function returns success or failure

### Task graph (core)

- Add a task. Reject a duplicate ID.
- Reject a dependency on an unknown ID. Check this when the execution order is calculated, not when a task is added. If add task rejects it, a cycle cannot occur.
- Detect a cycle.
- Calculate the execution order: a dependency always comes before the task that needs it.
- When two tasks are ready at the same time, the task with the lower ID comes first. This makes the order deterministic.

### Thread-safe queue (runtime)

- A template class, header only
- Push, blocking pop, and close
- After close, a blocking pop returns the remaining items first, then returns with no item. It must not wait forever.

### Thread pool (runtime)

- A fixed number of worker threads
- Submit a job
- Shutdown: finish the jobs in the queue, then join all threads

### Executor (runtime)

- Runs a task graph on the thread pool
- Starts a task only when all its dependencies have succeeded
- Runs independent tasks in parallel
- If a task fails, all tasks that depend on it are skipped
- Returns a result for each task: succeeded, failed, or skipped

## Tests

Set a CTest timeout of about 10 seconds on each test. Without a timeout, a deadlock bug stops the evaluation run. Register the tests with `gtest_discover_tests`, so that the filter and the timeout apply to each test.

### Core tests

- One task
- Linear chain: A, then B, then C
- Diamond: A before B and C, and B and C before D
- Order by ID for tasks that are ready at the same time
- Duplicate ID is rejected
- Unknown dependency is rejected
- Cycle detection: a task that depends on itself, and a cycle of three tasks

### Runtime tests

- Queue: first in, first out
- Queue: a blocking pop returns after close
- Queue: many producers and many consumers; no item is lost
- Thread pool: runs all submitted jobs
- Executor: each task starts only after its dependencies finish
- Executor: a failed task causes its dependents to be skipped
- Stress test: a graph of a few hundred tasks, run many times

The stress test is important. A race condition bug fails some runs but not all runs. This makes a real flaky test.

## Build environment

### Dockerfile

- An Ubuntu LTS base image (24.04), for linux/amd64
- A C++ compiler, CMake, Ninja, GoogleTest, and git
- Set the platform in the build command, not in the `FROM` line: `docker build --platform linux/amd64 -t task-scheduler-env:1 .`
- Published to GHCR (public) as `ghcr.io/ivybot4/task-scheduler-env:1`, digest `sha256:e86bb4300d25701594a28b9d98d693dd153fb99033d87d9d7ed275ba43d0296c`. CI pulls the image by this digest.

The scripts run inside the container.

### scripts/build.sh

- Configures and builds the project
- Accepts an option for a clean build
- Prints the output and returns the exit code

### scripts/test.sh

- Runs all tests with `ctest --output-on-failure`
- Accepts an optional test name filter (`ctest -R`)
- Accepts an optional repeat count to find flaky tests (`ctest --repeat until-fail:N`)
- Prints the output and returns the exit code

## Stability check before the bugs

- Run the full test suite 50 times in the container.
- All runs must pass.
- If any run fails, repair the code first.

If the clean code is flaky, the bug results are not valid.

## Bug catalog

Make each bug on its own branch from the stable main branch. Save each bug as a patch file in `bugs/patches/`. Record each bug in `bugs/catalog.md` with these fields: ID, class, branch, files, description, expected symptom, and correct fix.

### Planned bugs

| Class | Bug |
|---|---|
| Compiler error | Missing include in a header |
| Compiler error | Wrong type in the thread-safe queue template |
| Build configuration | A source file is missing from a CMake target |
| Build configuration | The link from `scheduler_runtime` to `scheduler_core` is missing |
| Test failure | Execution order puts a task before its dependency |
| Test failure | Cycle detection misses a cycle of three tasks |
| Test failure | The dependents of a failed task are not skipped |
| Flaky test | Missing lock on the queue |
| Flaky test | The completed-task counter is not atomic |
| Hang | Close does not wake the waiting workers |

### Check each bug

- Apply the patch to a clean main branch.
- Make sure that the symptom is the expected symptom.
- For a flaky bug, run the tests 20 times. The failure rate must be more than 0 and less than 100 percent.
- For a hang, make sure that the CTest timeout stops the test.

## Order of work

1. Create the repository, the Dockerfile, and the top-level CMake file. (Done)
2. Write the two scripts. (Done)
3. Build `scheduler_core` and its tests, with the CTest timeouts. (Done)
4. Build the queue, the thread pool, and the executor, with their tests. (Done)
5. Do the stability check.
6. Make, check, and record the bugs.
7. Write a short README. (Done)

## Done when

- A clean build in the container passes.
- The full test suite passes 50 times in a row.
- Each test has a timeout.
- The bug catalog has about 10 bugs, and each bug gives its expected symptom.
- You can explain every line of the code.
- All work is committed.

## Rules

- Do not change the tests to make a bug pass. The tests define correct behavior.
- Do not tune the agent on the held-out repository.
- Keep the code simple. This repository is a test bench, not a product.