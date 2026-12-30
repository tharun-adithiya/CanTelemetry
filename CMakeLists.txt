cmake_minimum_required(VERSION 3.20)
project(CanTelemetry CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
#Enforces clean, strict systems code
add_compile_options(-Wall -Wextra -Wpedantic -O2 -pthread)
#Includes directory for header files
include_directories(include)
#fetches raylib 5.5 from github
include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -g")
#Executable Target
add_executable(engine_sim 
    src/engine_sim.cpp 
    src/CanSocket.cpp
)
add_executable(can_receiver_lock_free
    src/main.cpp
    src/VehicleTelemetry.cpp
    src/CanSocket.cpp
    src/FrameDecoder.cpp
)
target_compile_definitions(can_receiver_lock_free PRIVATE USE_LOCK_FREE)
target_link_libraries(can_receiver_lock_free PRIVATE raylib m pthread dl)

add_executable(can_receiver_mutex
    src/main.cpp
    src/VehicleTelemetry.cpp
    src/CanSocket.cpp
    src/FrameDecoder.cpp
)
target_link_libraries(can_receiver_mutex PRIVATE raylib m pthread dl)

#Headless Lock-free benchmark
add_executable(bench_lock_free 

src/Bench_Sync.cpp 
src/VehicleTelemetry.cpp 
src/FrameDecoder.cpp
)
set_target_properties(bench_lock_free PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bench_build")
target_compile_definitions(bench_lock_free PRIVATE USE_LOCK_FREE)
target_link_libraries(bench_lock_free PRIVATE raylib pthread)

# Headless Mutex Benchmark
add_executable(bench_mutex 

src/Bench_Sync.cpp 
src/VehicleTelemetry.cpp 
src/FrameDecoder.cpp)
set_target_properties(bench_mutex PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bench_build")
target_link_libraries(bench_mutex PRIVATE raylib pthread)