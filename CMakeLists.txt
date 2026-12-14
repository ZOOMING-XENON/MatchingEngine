cmake_minimum_required(VERSION 3.20)
project(MatchingEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(engine src/loader.cpp src/orderbook.cpp)
target_include_directories(engine PUBLIC ${PROJECT_SOURCE_DIR}/include)

add_executable(matching_engine main.cpp)
target_link_libraries(matching_engine PRIVATE engine)

enable_testing()

foreach(test_name IN ITEMS test_orderbook_submit test_orderbook_cancel test_orderbook_modify)
    add_executable(${test_name} test/unit/${test_name}.cpp)
    target_link_libraries(${test_name} PRIVATE engine)
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

add_executable(test_input test/unit/test_input.cpp)
target_link_libraries(test_input PRIVATE engine)
add_test(NAME test_input
    COMMAND test_input
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/test
)

add_executable(test_engine test/e2e/test_engine.cpp)
target_link_libraries(test_engine PRIVATE engine)
target_compile_definitions(test_engine PRIVATE CASE_DIR="${PROJECT_SOURCE_DIR}/test/e2e/cases")
add_test(NAME test_engine
    COMMAND test_engine
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/test/e2e
)

option(MATCHING_ENGINE_BUILD_BENCHMARKS "Build MatchingEngine benchmarks" OFF)
if(MATCHING_ENGINE_BUILD_BENCHMARKS)
    set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "Build Google Benchmark's own tests")
    add_subdirectory(benchmark)
    add_subdirectory(bench)
endif()
