cmake_minimum_required(VERSION 3.14)
project(async-logger VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Library target — reusable in other projects
add_library(asynclog
    src/logger.cpp
)
target_include_directories(asynclog PUBLIC include)
target_compile_options(asynclog PRIVATE -Wall -Wextra -Wpedantic)

# Demo executable
add_executable(demo src/main.cpp)
target_link_libraries(demo PRIVATE asynclog)

# Link pthreads on Linux/Mac
find_package(Threads REQUIRED)
target_link_libraries(asynclog PUBLIC Threads::Threads)
