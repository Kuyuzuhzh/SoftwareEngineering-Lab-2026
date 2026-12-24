cmake_minimum_required(VERSION 3.20)

project(SharedLedgerSkeleton VERSION 0.1 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "This project requires Windows 11.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
endif()

include(CTest)

add_library(ledger_common INTERFACE)
target_include_directories(
    ledger_common
    INTERFACE include
)

add_library(ledger_datastore STATIC
    src/datastore/FileDataStore.cpp
    src/datastore/FileDataStore.h
    src/datastore/JsonSnapshot.cpp
    src/datastore/JsonSnapshot.h
)
target_link_libraries(ledger_datastore PUBLIC ledger_common)
target_compile_definitions(ledger_datastore PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

add_library(ledger_service STATIC
    src/service/LedgerService.cpp
    src/service/LedgerService.h
)
target_include_directories(ledger_service PRIVATE src)
target_compile_definitions(ledger_service PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(
    ledger_service
    PUBLIC ledger_common
    PRIVATE ledger_datastore
)

add_executable(ledger_ui WIN32
    src/ui/main.cpp
    src/ui/OperationsDialog.cpp
    src/ui/OperationsDialog.h
    src/ui/Win32FileDialog.cpp
    src/ui/Win32FileDialog.h
)
target_compile_definitions(
    ledger_ui
    PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
)
target_link_libraries(ledger_ui PRIVATE ledger_service Comdlg32)

add_library(ledger_console_ui STATIC
    src/ui/ConsoleController.cpp
    src/ui/ConsoleController.h
)
target_include_directories(ledger_console_ui PUBLIC src)
target_link_libraries(ledger_console_ui PRIVATE ledger_service)
target_compile_definitions(
    ledger_console_ui
    PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX
)

add_executable(ledger_console src/ui/console_main.cpp)
target_link_libraries(ledger_console PRIVATE ledger_console_ui ledger_service)

add_library(ledger_ui_paths STATIC
    src/ui/ProjectPaths.cpp
    src/ui/ProjectPaths.h
)
target_include_directories(ledger_ui_paths PUBLIC src)
target_compile_definitions(ledger_ui_paths PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(ledger_ui PRIVATE ledger_ui_paths)

if(MSVC)
    target_compile_options(ledger_datastore PRIVATE /W4 /permissive-)
    target_compile_options(ledger_service PRIVATE /W4 /permissive-)
    target_compile_options(ledger_ui PRIVATE /W4 /permissive-)
    target_compile_options(ledger_console_ui PRIVATE /W4 /permissive-)
    target_compile_options(ledger_console PRIVATE /W4 /permissive-)
    target_compile_options(ledger_ui_paths PRIVATE /W4 /permissive-)
endif()

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)

    add_executable(ledger_review_entry_gtest tests/review_entry_gtest.cpp)
    target_include_directories(ledger_review_entry_gtest PRIVATE src)
    target_link_libraries(
        ledger_review_entry_gtest
        PRIVATE ledger_service GTest::gtest GTest::gtest_main
    )
    if(MSVC)
        target_compile_options(
            ledger_review_entry_gtest
            PRIVATE /W4 /permissive-
        )
    endif()

    include(GoogleTest)
    gtest_discover_tests(
        ledger_review_entry_gtest
        DISCOVERY_TIMEOUT 30
    )

    add_executable(
        ledger_capacity_cleanup_gtest
        tests/capacity_cleanup_gtest.cpp
    )
    target_include_directories(ledger_capacity_cleanup_gtest PRIVATE src)
    target_link_libraries(
        ledger_capacity_cleanup_gtest
        PRIVATE ledger_service GTest::gtest GTest::gtest_main
    )
    if(MSVC)
        target_compile_options(
            ledger_capacity_cleanup_gtest
            PRIVATE /W4 /permissive-
        )
    endif()
    gtest_discover_tests(
        ledger_capacity_cleanup_gtest
        DISCOVERY_TIMEOUT 30
    )

    add_executable(
        ledger_path_binding_gtest
        tests/path_binding_gtest.cpp
    )
    target_include_directories(ledger_path_binding_gtest PRIVATE src)
    target_link_libraries(
        ledger_path_binding_gtest
        PRIVATE ledger_service ledger_datastore GTest::gtest GTest::gtest_main
    )
    if(MSVC)
        target_compile_options(
            ledger_path_binding_gtest
            PRIVATE /W4 /permissive-
        )
    endif()
    gtest_discover_tests(
        ledger_path_binding_gtest
        DISCOVERY_TIMEOUT 30
    )

    add_executable(
        ledger_concurrent_save_gtest
        tests/concurrent_save_gtest.cpp
    )
    target_include_directories(ledger_concurrent_save_gtest PRIVATE src)
    target_link_libraries(
        ledger_concurrent_save_gtest
        PRIVATE ledger_datastore GTest::gtest GTest::gtest_main
    )
    if(MSVC)
        target_compile_options(
            ledger_concurrent_save_gtest
            PRIVATE /W4 /permissive-
        )
    endif()
    gtest_discover_tests(
        ledger_concurrent_save_gtest
        DISCOVERY_TIMEOUT 30
    )

    add_executable(
        ledger_load_limits_gtest
        tests/load_limits_gtest.cpp
    )
    target_include_directories(ledger_load_limits_gtest PRIVATE src)
    target_link_libraries(
        ledger_load_limits_gtest
        PRIVATE ledger_datastore GTest::gtest GTest::gtest_main
    )
    if(MSVC)
        target_compile_options(
            ledger_load_limits_gtest
            PRIVATE /W4 /permissive-
        )
    endif()
    gtest_discover_tests(
        ledger_load_limits_gtest
        DISCOVERY_TIMEOUT 30
    )
endif()
