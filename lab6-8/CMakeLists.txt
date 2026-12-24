cmake_minimum_required(VERSION 3.16)

project(distributed_system C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_path(RABBITMQ_INCLUDE_DIR
    NAMES amqp.h
    PATHS
        /opt/homebrew/opt/rabbitmq-c/include
        /usr/local/include
    REQUIRED
)

find_library(RABBITMQ_LIBRARY
    NAMES rabbitmq
    PATHS
        /opt/homebrew/opt/rabbitmq-c/lib
        /usr/local/lib
    REQUIRED
)

add_executable(manager
    src/manager/main.c
    src/manager/command_parser.c
    src/manager/tree_manager.c
    src/manager/heartbeat_monitor.c
    src/manager/process_manager.c
    src/common/rabbitmq_client.c
    src/common/message.c
)
add_executable(worker
    src/worker/main.c
    src/worker/timer.c
    src/worker/command_handler.c
    src/worker/heartbeat_sender.c
    src/common/rabbitmq_client.c
    src/common/message.c
)
add_executable(rabbitmq_test src/manager/rabbitmq_test.c)
add_executable(
    rabbitmq_send_test
    src/manager/rabbitmq_send_test.c
    src/common/rabbitmq_client.c
    src/common/message.c
)

foreach(target manager worker rabbitmq_test rabbitmq_send_test)
    target_include_directories(${target} PRIVATE
        ${RABBITMQ_INCLUDE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/config
        ${CMAKE_CURRENT_SOURCE_DIR}/src/common
    )

    target_link_libraries(${target} PRIVATE
        ${RABBITMQ_LIBRARY}
    )
endforeach()

set_target_properties(
    manager worker rabbitmq_test rabbitmq_send_test
    PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
