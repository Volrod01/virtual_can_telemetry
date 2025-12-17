cmake_minimum_required(VERSION 3.16)

project(ecu_engine C)

add_executable(ecu_engine
    src/ecu_engine.c
)

target_include_directories(ecu_engine
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(ecu_engine
    PUBLIC
    logger
    can_socket
    m
)

