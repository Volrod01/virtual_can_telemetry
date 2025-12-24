cmake_minimum_required(VERSION 3.16)
project(virtual_can_telemetry C)

set(CMAKE_C_STANDARD 11)

option(BUILD_SHARED_LIBS "Build shared libraries" OFF)

enable_testing()

add_subdirectory(ecu)
add_subdirectory(tests)
