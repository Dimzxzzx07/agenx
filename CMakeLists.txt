cmake_minimum_required(VERSION 3.16)
project(agenx VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BUILD_TESTS "Build tests" OFF)
option(BUILD_CLI "Build CLI tool" ON)
option(BUILD_SERVER "Build server" ON)

find_package(Threads REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(CURL REQUIRED)

find_package(PkgConfig REQUIRED)
pkg_check_modules(YAML_CPP REQUIRED yaml-cpp)

include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${CMAKE_SOURCE_DIR}/include/httplib)
include_directories(${CMAKE_SOURCE_DIR}/src)
include_directories(${CMAKE_SOURCE_DIR}/src/core)
include_directories(${CMAKE_SOURCE_DIR}/src/cli)
include_directories(${CMAKE_SOURCE_DIR}/src/api)
include_directories(${YAML_CPP_INCLUDE_DIRS})

set(SOURCES
    src/core/engine.cpp
    src/core/scheduler.cpp
    src/core/worker.cpp
    src/core/task.cpp
    src/core/cluster.cpp
    src/core/shared_memory.cpp
    src/core/websocket.cpp
    src/core/metrics.cpp
    src/core/auto_scaler.cpp
    src/core/fault_tolerance.cpp
    src/core/event_bus.cpp
)

set(CLI_SOURCES
    src/core/main.cpp
    src/cli/cli.cpp
    src/cli/commands.cpp
)

set(SERVER_SOURCES
    src/server_main.cpp
    src/api/server.cpp
    src/api/routes.cpp
)

add_library(agenx_core STATIC ${SOURCES})
target_compile_definitions(agenx_core PRIVATE -DAGENX_BUILD)
target_link_libraries(agenx_core Threads::Threads OpenSSL::SSL OpenSSL::Crypto CURL::libcurl ${YAML_CPP_LIBRARIES})

if(BUILD_CLI)
    add_executable(agenx-cli ${CLI_SOURCES})
    target_link_libraries(agenx-cli agenx_core Threads::Threads readline)
    target_compile_definitions(agenx-cli PRIVATE -DAGENX_CLI)
    install(TARGETS agenx-cli DESTINATION bin)
endif()

if(BUILD_SERVER)
    add_executable(agenx-server ${SERVER_SOURCES})
    target_link_libraries(agenx-server agenx_core Threads::Threads ${YAML_CPP_LIBRARIES})
    target_compile_definitions(agenx-server PRIVATE -DAGENX_SERVER)
    install(TARGETS agenx-server DESTINATION bin)
endif()

if(BUILD_TESTS)
    enable_testing()
    add_executable(agenx_tests tests/test_engine.cpp tests/test_scheduler.cpp)
    target_link_libraries(agenx_tests agenx_core Threads::Threads GTest::gtest)
    add_test(NAME engine_test COMMAND agenx_tests)
endif()

install(FILES config/cluster.yaml DESTINATION /etc/agenx/)
install(DIRECTORY config/tasks/ DESTINATION /etc/agenx/tasks/)
