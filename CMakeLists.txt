cmake_minimum_required(VERSION 3.20)
project(CanTelemetry CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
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

#Executable Target
add_executable(can_receiver

    src/main.cpp
    src/VehicleTelemetry.cpp
    src/CanSocket.cpp
    src/FrameDecoder.cpp
)
target_link_libraries(can_receiver PRIVATE raylib m pthread dl)