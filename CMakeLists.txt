cmake_minimum_required(VERSION 3.10)
project(MulticoreShowcase)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include directories
include_directories(cpp/thread_pool)

# Create ThreadPool library
add_library(thread_pool 
    cpp/thread_pool/thread_pool.cpp 
    cpp/thread_pool/thread_pool.h
)

# Connect threads (needed for Linux/Unix, often default on Windows but good practice)
find_package(Threads REQUIRED)
target_link_libraries(thread_pool Threads::Threads)

# Create Pipeline Executable
add_executable(realtime_pipeline cpp/pipelines/realtime_pipeline.cpp)
target_link_libraries(realtime_pipeline thread_pool)

# Optional: Add a test executable for thread pool strictly
add_executable(pool_test cpp/thread_pool/thread_pool.cpp) 
# Wait, I don't have a main for pool_test yet. I'll just skip it or add a quick main if needed.
# For now, let's just stick to the pipeline.

# If we wanted to test the thread pool specifically we could add a simple main
file(WRITE ${CMAKE_BINARY_DIR}/pool_test_main.cpp 
    "#include \"../cpp/thread_pool/thread_pool.h\"\n"
    "#include <iostream>\n"
    "int main() {\n"
    "    ThreadPool pool(4);\n"
    "    auto result = pool.enqueue([](int answer) { return answer; }, 42);\n"
    "    std::cout << \"Result: \" << result.get() << std::endl;\n"
    "    return 0;\n"
    "}\n"
)
add_executable(test_thread_pool ${CMAKE_BINARY_DIR}/pool_test_main.cpp)
target_link_libraries(test_thread_pool thread_pool)
