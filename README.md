# Task Scheduler

A small C++17 task scheduler: a task graph with dependencies, a thread pool, and a parallel executor.

## Requirements

Docker.

## Build and test

```bash
docker build --platform linux/amd64 -t task-scheduler-env:1 .
docker run --rm --platform linux/amd64 -v "$PWD":/workspace task-scheduler-env:1 scripts/build.sh
docker run --rm --platform linux/amd64 -v "$PWD":/workspace task-scheduler-env:1 scripts/test.sh
```

`scripts/test.sh [filter] [repeat-count]` runs only the tests that match the filter, and repeats them until the first failure.

## Layout

- `core/`: task and task graph (execution order, cycle detection)
- `runtime/`: thread-safe queue, thread pool, executor
- `tests/`: GoogleTest tests
- `scripts/`: build and test scripts
- `bugs/`: known bugs, as patches
