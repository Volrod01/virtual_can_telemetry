cmake_minimum_required(VERSION 3.16)

# Logger tests
add_executable(logger_tests
    test_logger.c
)

target_link_libraries(logger_tests
    PRIVATE
        logger
)

add_test(NAME logger_tests COMMAND logger_tests)

# CAN socket tests
add_executable(can_socket_tests
    test_can_socket.c
)

target_link_libraries(can_socket_tests
    PRIVATE
        can_socket
)

add_test(NAME can_socket_tests COMMAND can_socket_tests)

# ECU engine tests
add_executable(ecu_engine_tests
    test_ecu_engine.c
)

target_include_directories(ecu_engine_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/ecu/engine/include
)

target_link_libraries(ecu_engine_tests
    PRIVATE
        can_socket
        m
)

add_test(NAME ecu_engine_tests COMMAND ecu_engine_tests)
