cmake_minimum_required(VERSION 3.16)
project(sis-project VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBPQXX REQUIRED libpqxx)

add_library(sis_core STATIC
    src/Logger.cpp
    src/Validator.cpp
    src/Database.cpp
    src/StudentRepository.cpp
    src/Cli.cpp
)

target_include_directories(sis_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${LIBPQXX_INCLUDE_DIRS}
)

target_link_libraries(sis_core PUBLIC
    ${LIBPQXX_LIBRARIES}
    pq
)

target_compile_options(sis_core PRIVATE
    -Wall -Wextra -Wpedantic
)

add_executable(sis src/main.cpp)
target_link_libraries(sis PRIVATE sis_core)
target_compile_options(sis PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/unit_tests.cpp")
    add_executable(unit_tests tests/unit_tests.cpp)
    target_link_libraries(unit_tests PRIVATE sis_core)
    target_compile_options(unit_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME sis_unit_tests COMMAND unit_tests)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration_tests.cpp")
    add_executable(integration_tests tests/integration_tests.cpp)
    target_link_libraries(integration_tests PRIVATE sis_core)
    target_compile_options(integration_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME sis_integration_tests COMMAND integration_tests)
endif()
