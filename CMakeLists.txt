cmake_minimum_required(VERSION 3.14)
project(riscv-ai-kernel-sim VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(riscv_ai_sim
    src/main.cpp
    src/instruction.cpp
    src/config.cpp
    src/stats.cpp
    src/simulator.cpp
    src/cache.cpp
    src/memory_system.cpp
    src/pipeline_simulator.cpp
    src/rob.cpp
    src/register_renamer.cpp
    src/issue_queue.cpp
    src/functional_unit.cpp
    src/ooo_simulator.cpp
)

target_include_directories(riscv_ai_sim PRIVATE include)

add_executable(test_rob
    tests/test_rob.cpp
    src/rob.cpp
)

target_include_directories(test_rob PRIVATE include)

add_executable(test_register_renamer
    tests/test_register_renamer.cpp
    src/register_renamer.cpp
)

target_include_directories(test_register_renamer PRIVATE include)

add_executable(test_issue_queue
    tests/test_issue_queue.cpp
    src/issue_queue.cpp
)

target_include_directories(test_issue_queue PRIVATE include)

add_executable(test_functional_unit
    tests/test_functional_unit.cpp
    src/functional_unit.cpp
)

target_include_directories(test_functional_unit PRIVATE include)
