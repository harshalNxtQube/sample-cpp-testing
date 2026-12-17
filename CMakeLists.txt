cmake_minimum_required(VERSION 3.16)
project(bms_uvcan_simulator VERSION 1.0.0 LANGUAGES CXX)

include(CTest)
include(GNUInstallDirs)

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
option(BMS_ENABLE_SANITIZERS "Enable address and undefined-behavior sanitizers" OFF)

add_library(bms_project_options INTERFACE)
target_compile_features(bms_project_options INTERFACE cxx_std_17)
if(MSVC)
    target_compile_options(bms_project_options INTERFACE /W4 /permissive-)
else()
    target_compile_options(bms_project_options INTERFACE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

if(BMS_ENABLE_SANITIZERS)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(bms_project_options INTERFACE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
        )
        target_link_options(bms_project_options INTERFACE
            -fsanitize=address,undefined
        )
    else()
        message(FATAL_ERROR "BMS_ENABLE_SANITIZERS requires GCC or Clang")
    endif()
endif()

add_library(bms_domain STATIC
    src/domain/battery_simulator.cpp
    src/domain/battery_spec.cpp
    src/domain/battery_state.cpp
)
target_include_directories(bms_domain PUBLIC include)
target_link_libraries(bms_domain PUBLIC bms_project_options)

add_library(bms_application STATIC
    src/application/battery_simulation_service.cpp
)
target_include_directories(bms_application PUBLIC include)
target_link_libraries(bms_application PUBLIC bms_domain)

add_library(bms_adapters STATIC
    src/adapters/command_line_options.cpp
    src/adapters/console_battery_publisher.cpp
)
target_include_directories(bms_adapters PUBLIC include)
target_link_libraries(bms_adapters PUBLIC bms_application)

add_executable(bms_uvcan_simulator src/main.cpp)
target_link_libraries(bms_uvcan_simulator PRIVATE bms_adapters)

install(TARGETS bms_uvcan_simulator
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(BUILD_TESTING)
    find_package(GTest 1.14 CONFIG QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        if(POLICY CMP0135)
            cmake_policy(SET CMP0135 NEW)
        endif()
        FetchContent_Declare(googletest
            URL https://github.com/google/googletest/archive/b514bdc898e2951020cbdca1304b75f5950d1f59.tar.gz
            URL_HASH SHA256=9257316d65d6259f6596bc4fa5464092305ab3f3d9dc6d7e5780ab462d8baa64
        )
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(bms_unit_tests
        tests/unit/battery_simulator_test.cpp
        tests/unit/battery_simulation_service_test.cpp
        tests/unit/command_line_options_test.cpp
        tests/unit/console_battery_publisher_test.cpp
    )
    target_link_libraries(bms_unit_tests PRIVATE
        bms_adapters
        GTest::gtest_main
    )

    include(GoogleTest)
    gtest_discover_tests(bms_unit_tests
        DISCOVERY_MODE PRE_TEST
        PROPERTIES TIMEOUT 5
    )
endif()
