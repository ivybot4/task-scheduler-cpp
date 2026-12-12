# Task Scheduler

A small C++17 task scheduler: a task graph with dependencies, a thread pool, and a parallel executor.

## Requirements

Docker.

## Build and test

```bash
docker build --platform linux/amd64 -t task-scheduler-env:2 .
docker run --rm --platform linux/amd64 -v "$PWD":/workspace task-scheduler-env:2 scripts/build.sh
docker run --rm --platform linux/amd64 -v "$PWD":/workspace task-scheduler-env:2 scripts/test.sh
```

`scripts/test.sh [filter] [repeat-count]` runs only the tests that match the filter, and repeats them until the first failure.

CI runs the same build and tests on each push, in the published image `ghcr.io/ivybot4/task-scheduler-env:2` (pinned by digest).

## Demo

```bash
docker run --rm --platform linux/amd64 -v "$PWD":/workspace task-scheduler-env:2 bash -c "scripts/build.sh && build/demo/scheduler_demo"
```

The demo runs a 14-task build pipeline on 4 threads, where one task fails, and writes `trace.json`. Open it at https://ui.perfetto.dev to see the timeline.

## Layout

- `core/`: task and task graph (execution order, cycle detection)
- `runtime/`: thread-safe queue, thread pool, executor
- `tests/`: GoogleTest tests
- `demo/`: the timeline demo
- `scripts/`: build and test scripts
- `bugs/`: known bugs, as patches, described in `bugs/catalog.md`
- `.github/workflows/`: CI
