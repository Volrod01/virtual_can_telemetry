cmake_minimum_required(VERSION 3.16)

project(utils C)

add_library(logger STATIC
    src/logger.c
)

target_include_directories(logger
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

set_target_properties(logger PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)
