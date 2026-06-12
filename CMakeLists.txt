cmake_minimum_required(VERSION 3.27)

project(CoolingController C CXX)

# -----------------------------------------------------------------------------
# Language standards
# -----------------------------------------------------------------------------

# Use C11 for production code
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Use C++17 for GoogleTest unit tests
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# -----------------------------------------------------------------------------
# Main application target
# -----------------------------------------------------------------------------

add_executable(cooling_controller
    src/main.c
    src/app/app.c
    src/app/state_machine.c
    src/sensors/temp_sensor.c
    src/sensors/power_input.c
    src/actuators/pump.c
    src/actuators/fan.c
    src/control/pi_controller.c
    src/control/cooling_control.c
    src/scheduler/scheduler.c
    src/scheduler/timer.c
    src/logging/logger.c
    src/system/watchdog.c
    src/system/can_bus.c
)

# Include directories for the main application
target_include_directories(cooling_controller PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/app
    ${CMAKE_CURRENT_SOURCE_DIR}/src/sensors
    ${CMAKE_CURRENT_SOURCE_DIR}/src/actuators
    ${CMAKE_CURRENT_SOURCE_DIR}/src/control
    ${CMAKE_CURRENT_SOURCE_DIR}/src/scheduler
    ${CMAKE_CURRENT_SOURCE_DIR}/src/logging
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system
)

# Enable nanosleep() and related POSIX APIs
target_compile_definitions(cooling_controller PRIVATE
    _POSIX_C_SOURCE=199309L
)

if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    # Common warning flags for the C application
    target_compile_options(cooling_controller PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )

    # Build the main application as a static executable
    target_link_options(cooling_controller PRIVATE
        -static
        -static-libgcc
    )
endif()

# -----------------------------------------------------------------------------
# Unit testing setup
# -----------------------------------------------------------------------------

# Enable CTest support
enable_testing()

# Fetch GoogleTest automatically
include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)

FetchContent_MakeAvailable(googletest)

# -----------------------------------------------------------------------------
# GoogleTest executable
# -----------------------------------------------------------------------------

add_executable(Gtests_cooling_controller
    tests/test_pi_controller.cpp
    tests/test_cooling_controller.cpp
    src/control/pi_controller.c
    src/control/cooling_control.c
)

# Include directories for unit tests
target_include_directories(Gtests_cooling_controller PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/tests
    ${CMAKE_CURRENT_SOURCE_DIR}/src/control
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system
)

# Link GoogleTest main
target_link_libraries(Gtests_cooling_controller PRIVATE
    GTest::gtest_main
)

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    # Common warning flags for the C++ test target
    target_compile_options(Gtests_cooling_controller PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )

    # Build the GoogleTest executable as a static executable
    target_link_options(Gtests_cooling_controller PRIVATE
        -static
        -static-libgcc
        -static-libstdc++
    )
endif()

# Register GoogleTest cases with CTest
include(GoogleTest)
gtest_discover_tests(Gtests_cooling_controller)