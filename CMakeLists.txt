cmake_minimum_required(VERSION 3.20)
project(MatchingEngine LANGUAGES CXX)

# C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 1. 公共代码编成一个静态库，主程序和测试都链接它
add_library(engine src/loader.cpp 
                  src/utils.cpp
                  src/submit.cpp
                  src/add.cpp
                  src/cancel.cpp
                  src/orderbook.cpp)
# PUBLIC：链接 engine 的目标也自动获得这个头文件路径
target_include_directories(engine PUBLIC ${PROJECT_SOURCE_DIR}/include)
#   PROJECT_SOURCE_DIR 是 CMake 在执行 project() 时自
#   动设置的变量。你的根目录 CMakeLists.txt 前面已经写
#   了 project(MatchingEngine LANGUAGES CXX)，所以这里
#   的 PROJECT_SOURCE_DIR 就是那份 CMakeLists.txt 所在
#   的目录。

# 2. 主程序
add_executable(matching_engine main.cpp) #这只是声明可执行文件，而不是确定生成
target_link_libraries(matching_engine PRIVATE engine)

# 3. 测试
enable_testing()

#0
add_executable(test_orderbook_submit
    test/unit/test_orderbook_submit.cpp
    src/orderbook.cpp)
target_include_directories(test_orderbook_submit PRIVATE ${PROJECT_SOURCE_DIR}/include)
add_test(NAME test_orderbook_submit COMMAND test_orderbook_submit)

add_executable(test_orderbook_cancel
    test/unit/test_orderbook_cancel.cpp
    src/orderbook.cpp)
target_include_directories(test_orderbook_cancel PRIVATE ${PROJECT_SOURCE_DIR}/include)
add_test(NAME test_orderbook_cancel COMMAND test_orderbook_cancel)

add_executable(test_orderbook_modify
    test/unit/test_orderbook_modify.cpp
    src/orderbook.cpp)
target_include_directories(test_orderbook_modify PRIVATE ${PROJECT_SOURCE_DIR}/include)
add_test(NAME test_orderbook_modify COMMAND test_orderbook_modify)

#1
add_executable(test_input test/unit/test_input.cpp)
target_link_libraries(test_input PRIVATE engine)
add_test(NAME test_input
      COMMAND test_input
      WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/test)  # 在 test/ 下运行，../data/test.csv 才能找到

#2
add_executable(test_submit test/unit/test_submit.cpp)
target_link_libraries(test_submit PRIVATE engine)
target_compile_definitions(test_submit PRIVATE
      CASE_DIR_UNIT="${PROJECT_SOURCE_DIR}/test/unit/cases"   
)
add_test(NAME test_submit
      COMMAND test_submit
      WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/test)

#3
add_executable(test_GTC test/unit/test_GTC.cpp)
target_link_libraries(test_GTC PRIVATE engine)
target_compile_definitions(test_GTC PRIVATE
      CASE_DIR_UNIT="${PROJECT_SOURCE_DIR}/test/unit/cases"   
)
add_test(NAME test_GTC
      COMMAND test_GTC
      WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/test)
#5
add_executable(test_FOK test/unit/test_FOK.cpp)
target_link_libraries(test_FOK PRIVATE engine)
target_compile_definitions(test_FOK PRIVATE
      CASE_DIR_UNIT="${PROJECT_SOURCE_DIR}/test/unit/cases"   
)
add_test(NAME test_FOK
      COMMAND test_FOK
      WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/test)
#4
add_executable(test_engine test/e2e/test_engine.cpp)
target_compile_definitions(test_engine PRIVATE
CASE_DIR="${PROJECT_SOURCE_DIR}/test/e2e/cases"
) # 这里是为了让测试文件中的相对路径比较好找，所以在CMake里面定义了一个宏 CASE_DIR

target_link_libraries(test_engine PRIVATE engine)
add_test(NAME test_engine
      COMMAND test_engine
      WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/test/e2e)  
      # 在test/e2e/ 下运行，cases/01_simple_match/test.csv 才能找到
#6
add_executable(test_cancel test/unit/test_cancel.cpp)
target_link_libraries(test_cancel PRIVATE engine)
target_compile_definitions(test_cancel PRIVATE
      CASE_DIR_UNIT="${PROJECT_SOURCE_DIR}/test/unit/cases"   
)
add_test(NAME test_cancel
      COMMAND test_cancel
      WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/test)

# option(变量名称 "描述信息" 默认值)
option(MATCHING_ENGINE_BUILD_BENCHMARKS "Build MatchingEngine benchmarks" OFF)

if(MATCHING_ENGINE_BUILD_BENCHMARKS)
    set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "Build Google Benchmark's own tests") # 这个是google benchmark 自己有自己的测试程序，我们不需要
    add_subdirectory(benchmark)
    add_subdirectory(bench)
endif()
