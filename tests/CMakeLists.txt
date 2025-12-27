cmake_minimum_required(VERSION 3.16)

add_executable(logger_tests
    test_logger.c
)

target_link_libraries(logger_tests
    PRIVATE
        logger
)

add_test(NAME logger_tests COMMAND logger_tests)

add_executable(can_socket_tests
    test_can_socket.c
)

target_link_libraries(can_socket_tests
    PRIVATE
        can_socket
)

add_test(NAME can_socket_tests COMMAND can_socket_tests)
