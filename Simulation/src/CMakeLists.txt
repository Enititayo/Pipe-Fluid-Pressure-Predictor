cmake_minimum_required(VERSION 3.28)
project(Simulation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Read source files as UTF-8 (needed for Greek letters like ρ and Δ)
add_compile_options(/utf-8)

# The .cpp file with main(); the VS Code task passes the open file
set(MAIN_SOURCE "main.cpp" CACHE STRING "Source file containing main()")

find_package(Torch REQUIRED)
find_package(raylib CONFIG REQUIRED)
find_package(Eigen3 CONFIG REQUIRED)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${TORCH_CXX_FLAGS}")

add_executable(app ${MAIN_SOURCE})

# Name the .exe after the file being run, like your old task did
get_filename_component(EXE_NAME ${MAIN_SOURCE} NAME_WLE)
set_target_properties(app PROPERTIES OUTPUT_NAME ${EXE_NAME})

# Your C++20 modules (CMake works out the build order)
target_sources(app PRIVATE FILE_SET CXX_MODULES FILES objects.cpp variables.cpp)

target_link_libraries(app PRIVATE ${TORCH_LIBRARIES} raylib Eigen3::Eigen)

# Put the libtorch DLLs next to the .exe
file(GLOB TORCH_DLLS "${TORCH_INSTALL_PREFIX}/lib/*.dll")
add_custom_command(TARGET app POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${TORCH_DLLS} $<TARGET_FILE_DIR:app>)
