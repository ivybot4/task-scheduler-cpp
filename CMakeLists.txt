cmake_minimum_required(VERSION 3.28)

project(task_scheduler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra)

enable_testing()

find_package(GTest REQUIRED)

add_subdirectory(core)
add_subdirectory(runtime)
add_subdirectory(tests)
add_subdirectory(demo)
