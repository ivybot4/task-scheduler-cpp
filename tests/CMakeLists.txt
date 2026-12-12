add_executable(scheduler_tests
    core/task_graph_test.cpp
    runtime/thread_safe_queue_test.cpp
    runtime/thread_pool_test.cpp
    runtime/executor_test.cpp
)

target_link_libraries(scheduler_tests PRIVATE scheduler_core scheduler_runtime GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(scheduler_tests PROPERTIES TIMEOUT 10)
