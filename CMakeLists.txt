cmake_minimum_required(VERSION 3.16)
project(os_lab3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "This lab targets Linux")
endif()

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
add_executable(lab3 src/main.cpp src/input/input.cpp src/quicksort/quicksort.cpp src/quicksort/partition.cpp src/quicksort/threads.cpp src/utils/utils.cpp)
target_include_directories(lab3 PRIVATE src)
target_link_libraries(lab3 PRIVATE Threads::Threads)
target_compile_options(lab3 PRIVATE -Wall -Wextra -Wpedantic)

include(CTest)
if(BUILD_TESTING)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_test(NAME lab3_tests
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_lab3.py" $<TARGET_FILE:lab3>)
    set_tests_properties(lab3_tests PROPERTIES TIMEOUT 120)
endif()
