add_executable(bench_engine
    bench_engine.cpp
    workloads.cpp
)

target_link_libraries(bench_engine PRIVATE engine benchmark::benchmark_main)