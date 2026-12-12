# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Response Guidelines
Please follow these rules for every response:
1. Every response you give should strictly follow ASD-STE100.
2. Every response should start with "Hi Partner, here is your response:".
3. Do not give any suggested next steps or questions like “Want me to write a draft,” etc. unless explicitly asked to ask follow ups.
4. Do not generate any code or artifact unless explicitly asked to.

## Code Guidelines
Please follow the given guidelines for coding:
1. Think Before Coding
Don't assume. Don't hide confusion. Surface tradeoffs.

Before implementing:
State your assumptions explicitly. If uncertain, ask.
If multiple interpretations exist, present them - don't pick silently.
If a simpler approach exists, say so. Push back when warranted.
If something is unclear, stop. Name what's confusing. Ask.

2. Simplicity First
Minimum code that solves the problem. Nothing speculative.
No features beyond what was asked.
No abstractions for single-use code.
No "flexibility" or "configurability" that wasn't requested.
No error handling for impossible scenarios.
If you write 200 lines and it could be 50, rewrite it.
Ask yourself: "Would a senior engineer say this is overcomplicated?" If yes, simplify.

3. Surgical Changes
Touch only what you must. Clean up only your own mess.

When editing existing code:

Don't "improve" adjacent code, comments, or formatting.
Don't refactor things that aren't broken.
Match existing style, even if you'd do it differently.
If you notice unrelated dead code, mention it - don't delete it.
When your changes create orphans:

Remove imports/variables/functions that YOUR changes made unused.
Don't remove pre-existing dead code unless asked.
The test: Every changed line should trace directly to the user's request.

4. Goal-Driven Execution
Define success criteria. Loop until verified.

Transform tasks into verifiable goals:

"Add validation" → "Write tests for invalid inputs, then make them pass"
"Fix the bug" → "Write a test that reproduces it, then make it pass"
"Refactor X" → "Ensure tests pass before and after"
For multi-step tasks, state a brief plan:

1. [Step] → verify: [check]
2. [Step] → verify: [check]
3. [Step] → verify: [check]
Strong success criteria let you loop independently. Weak criteria ("make it work") require constant clarification.

However, do not run any LLM calls to verify. Skip this principle if it requires running small local models or making an LLM request. 

5. Never load any error with sensitive information in your chat.

## Status

Done: `scheduler_core` and `scheduler_runtime` with 15 tests (passed the 50-run stability check), scripts, README, the Perfetto demo (`demo/`), the GHCR image, CI on each push, and bugs 01 to 03 (each with a failed CI run on its branch). Left: bugs 04 to 10, added later while the user builds the agent in a separate repository. `plan.md` is the working plan: read it before any substantive work. It can change, so suggest better approaches when they exist.

## What this repo is

A deliberately small C++ task scheduler that serves as the **development test bench for an AI build-and-test triage agent**. The agent will later be evaluated on a held-out open-source C++ repo. The scheduler only needs to be correct, stable and simple; it is not a product.

## Working rules (from plan.md)

- **The user writes the scheduler code themselves** and must be able to explain every line. Explain, review and debug; do not write project code unless the user explicitly asks.
- **Never change tests to make a bug pass.** The tests define correct behavior.
- Keep the code simple. Out of scope: priorities, cancellation, retries, per-task timeouts, caching, a CLI.
- GoogleTest comes from the Docker image via `find_package`. **CMake must not download anything** (no `FetchContent`): the agent sandbox has no network.
- C++17 (`CMAKE_CXX_STANDARD_REQUIRED`, no GNU extensions) and `-Wall -Wextra`, set once in the top-level `CMakeLists.txt`.

## Commands

All builds and tests run in the Docker image `task-scheduler-env:2` (Ubuntu 24.04, **linux/amd64**, GCC 13.3, CMake 3.28, Ninja, GoogleTest 1.14). The host is an arm64 Mac, so amd64 runs emulated.

The image is published (public) as `ghcr.io/ivybot4/task-scheduler-env:2`, digest `sha256:bd35347a15abf272b09d11891931cc86f73fa716ee86f6b760a6c04c6b613c91`. CI (`.github/workflows/ci.yml`) pulls it by this digest. If the Dockerfile changes, build and push a new tag (`:3`), then update the digest in the workflow and here.

```bash
# Build the image. Set the platform here, not in the Dockerfile's FROM line:
# a constant FROM --platform makes an image labeled arm64 that holds amd64 binaries.
docker build --platform linux/amd64 -t task-scheduler-env:2 .
```

The scripts run **inside** the container (they call `cmake`/`ctest` directly; the agent sandbox has no Docker). From the Mac, prefix each one with `docker run --rm --platform linux/amd64 -v "$PWD":/workspace task-scheduler-env:2`.

```bash
scripts/build.sh            # configure (Ninja) + build into build/
scripts/build.sh --clean    # delete build/ first
scripts/test.sh             # ctest --output-on-failure
scripts/test.sh <filter>    # single test / subset (ctest -R <filter>)
scripts/test.sh "" 50       # flakiness hunt over all tests (--repeat until-fail:50)
scripts/test.sh <filter> 50 # flakiness hunt over matching tests
```

`test.sh` uses `--no-tests=error`, so zero matching tests is a failure (exit 8), not a pass.

Every test must have a CTest `TIMEOUT` of about 10 s, set in CMake, so a deadlock bug fails instead of hanging the evaluation run. Register GoogleTest cases with `gtest_discover_tests`, not one `add_test`, so `-R` and the timeout apply to each test.

`build.sh` always builds with `CMAKE_BUILD_TYPE=Debug` (`-g`, no optimization). Keep it fixed: the build type changes thread timing, so it changes the failure rate of the flaky bugs.

ThreadSanitizer does not work in the amd64 container on the Mac (emulation gives "unexpected memory mapping"). It works on a real x86-64 host.

## Architecture

Three CMake targets. The split into two libraries is intentional: it makes linker and CMake bugs possible to plant.

- `scheduler_core` (static, `core/`): task (string ID, dependency IDs, work function returning success or failure) and task graph. Rejects duplicate IDs, unknown dependencies and cycles. The execution order is a topological sort where **ties among ready tasks are broken by lowest ID**, which makes it deterministic and testable. No threads.
- `scheduler_runtime` (static, `runtime/`, links `scheduler_core`): a header-only template thread-safe queue (push, blocking pop, close; after close, pop must return empty and never block forever); a fixed-size thread pool (shutdown drains the queue, then joins); and an executor that runs the graph on the pool. A task starts only after all its dependencies succeed, independent tasks run in parallel, and dependents of a failed task are **skipped**. The result for each task is succeeded, failed or skipped.
- `scheduler_tests` (`tests/core`, `tests/runtime`): GoogleTest. The runtime stress test (a few hundred tasks, run many times) is what turns race bugs into real flaky failures.

Public headers live under `<lib>/include/scheduler/`.

## Bug catalog workflow

1. Before planting any bug, the clean `main` must pass the full suite **50 times in a row** in the container.
2. Each bug (~10: compile, CMake/link, wrong result, flaky race, hang) gets its own branch off stable `main`, a patch in `bugs/patches/`, and an entry in `bugs/catalog.md` with: ID, class, branch, files, description, expected symptom, correct fix.
3. Verify each one: a flaky bug fails in more than 0% and less than 100% of 20 runs; a hang is stopped by the CTest timeout.
4. Branch names and commit messages must not reveal the bug (`bug/04`, "Simplify ..."), because the agent sees them. The descriptive name goes only in the patch file name.
5. Push each bug branch so CI makes a real failed run. Measure flaky bugs on GitHub Actions (native x86-64), not in the emulated container on the Mac: the failure rate differs.
