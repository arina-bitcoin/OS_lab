cmake_minimum_required(VERSION 3.16)
project(dag_job_scheduler C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

find_package(Threads REQUIRED)

# libyaml: сначала через pkg-config, затем поиском вручную (Homebrew и т.п.)
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(YAML QUIET yaml-0.1)
endif()

if(NOT YAML_FOUND)
    find_path(YAML_INCLUDE_DIRS yaml.h
              HINTS /opt/homebrew/include /usr/local/include)
    find_library(YAML_LIBRARIES NAMES yaml
                 HINTS /opt/homebrew/lib /usr/local/lib)
    if(NOT YAML_INCLUDE_DIRS OR NOT YAML_LIBRARIES)
        file(WRITE "${CMAKE_SOURCE_DIR}/svacer-upload.log"
             "DIAG: libyaml not found\n"
             "PkgConfig_FOUND=${PkgConfig_FOUND}\n"
             "YAML_FOUND=${YAML_FOUND}\n"
             "YAML_INCLUDE_DIRS=${YAML_INCLUDE_DIRS}\n"
             "YAML_LIBRARIES=${YAML_LIBRARIES}\n"
             "CMAKE_VERSION=${CMAKE_VERSION}\n"
             "CMAKE_C_COMPILER=${CMAKE_C_COMPILER}\n")
        message(FATAL_ERROR "libyaml not found (brew install libyaml)")
    endif()
endif()

# Основная библиотека: всё, кроме main.c (чтобы тесты линковали её же).
add_library(dagcore STATIC
    src/job.c
    src/config_parser.c
    src/graph_validator.c
    src/barrier_manager.c
    src/job_executor.c
    src/scheduler.c
)

target_include_directories(dagcore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${YAML_INCLUDE_DIRS}
)

if(YAML_LIBRARY_DIRS)
    target_link_directories(dagcore PUBLIC ${YAML_LIBRARY_DIRS})
endif()

target_link_libraries(dagcore PUBLIC ${YAML_LIBRARIES} Threads::Threads)

# nanosleep / clock_gettime / pthread при -std=c11 требуют POSIX-макрос.
target_compile_definitions(dagcore PUBLIC _POSIX_C_SOURCE=200809L)
target_compile_options(dagcore PUBLIC -Wall -Wextra -Wpedantic)

add_executable(dag_scheduler src/main.c)
target_link_libraries(dag_scheduler PRIVATE dagcore)

# ---- Тесты (CTest) ----
enable_testing()

set(TEST_CONFIG_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tests/configs")

foreach(test_name test_config test_graph test_barrier test_scheduler)
    add_executable(${test_name} tests/${test_name}.c)
    target_link_libraries(${test_name} PRIVATE dagcore)
    target_compile_definitions(${test_name} PRIVATE
        TEST_CONFIG_DIR="${TEST_CONFIG_DIR}")
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
