cmake_minimum_required(VERSION 3.16)

project(ecu_gearbox C)

add_executable(ecu_gearbox
    src/ecu_gearbox.c
)

target_include_directories(ecu_gearbox
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(ecu_gearbox
    PUBLIC
    logger
    m
)
