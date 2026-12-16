# GPT Generation
find_package(Threads REQUIRED)

add_executable(bench_engine
    bench_engine.cpp
    workloads.cpp
    ${PROJECT_SOURCE_DIR}/src/orderbook.cpp
)
target_include_directories(bench_engine PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_compile_definitions(bench_engine PRIVATE ENABLE_COUT=0)
target_link_libraries(bench_engine PRIVATE benchmark::benchmark_main Threads::Threads)
