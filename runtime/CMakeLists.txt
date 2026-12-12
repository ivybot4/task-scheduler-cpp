find_package(Threads REQUIRED)

add_library(scheduler_runtime STATIC
    src/executor.cpp
    src/thread_pool.cpp
)

target_include_directories(scheduler_runtime PUBLIC include)
target_link_libraries(scheduler_runtime PUBLIC scheduler_core Threads::Threads)
