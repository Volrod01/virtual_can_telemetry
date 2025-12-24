cmake_minimum_required(VERSION 3.16)

project(utils C)

add_library(logger STATIC
    src/logger.c
)

add_library(can_socket STATIC
    src/can_socket.c
)

target_include_directories(logger
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_include_directories(can_socket
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(can_socket
    PUBLIC
        logger
)

set_target_properties(logger PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)

set_target_properties(can_socket PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)
