add_library(scheduler_core STATIC
    src/task_graph.cpp
)

target_include_directories(scheduler_core PUBLIC include)
