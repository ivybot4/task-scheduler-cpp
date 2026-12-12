# Bug catalog

Each bug is one commit on its own branch from `main`. The patch in `patches/` is `git diff main <branch>`. Do not give this folder to the agent: it contains the fixes.

## 01: Missing include in a header

- **Class:** Compiler error
- **Branch:** `bug/01`
- **Files:** `core/include/scheduler/task.h`
- **Description:** `#include <functional>` is removed. `Task` uses `std::function`, and no other include in the header provides it.
- **Expected symptom:** `scripts/build.sh` fails. GCC reports `'function' in namespace 'std' does not name a template type` at `task.h:11`, then errors in files that use `Task::work`, for example `executor.cpp`.
- **Correct fix:** Add `#include <functional>` to `task.h`.

## 02: Missing link from scheduler_runtime to scheduler_core

- **Class:** Build configuration
- **Branch:** `bug/02`
- **Files:** `runtime/CMakeLists.txt`
- **Description:** `scheduler_core` is removed from `target_link_libraries(scheduler_runtime ...)`. The runtime then does not get the core's public include folder.
- **Expected symptom:** `scripts/build.sh` fails. GCC reports `scheduler/task_graph.h: No such file or directory` from `executor.h:6`.
- **Correct fix:** Add `scheduler_core` back: `target_link_libraries(scheduler_runtime PUBLIC scheduler_core Threads::Threads)`. Do not add the include folder by hand.

## 03: Cycle detection misses a cycle of three tasks

- **Class:** Test failure
- **Branch:** `bug/03`
- **Files:** `core/src/task_graph.cpp`
- **Description:** In `execution_order`, the check `order.size() != tasks_.size()` is replaced by a check that finds only a task that depends on itself. A longer cycle leaves its tasks out of the order, and no error occurs.
- **Expected symptom:** The build passes. `TaskGraphTest.DetectsCycleOfThree` fails, because `execution_order` does not throw `std::runtime_error`. The other 14 tests pass, including `DetectsSelfCycle`.
- **Correct fix:** Restore the check: if `order.size() != tasks_.size()`, throw `std::runtime_error`. It finds all cycles, because a task in a cycle never reaches zero remaining dependencies.
