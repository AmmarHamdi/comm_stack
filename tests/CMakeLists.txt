find_package(GTest QUIET)

if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.14.0
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

include(GoogleTest)

# ── Unit tests ──────────────────────────────────────────────────────────────
add_executable(unit_tests
    unit/test_framer.cpp
    unit/test_serializer.cpp
    unit/test_heartbeat.cpp
)
target_link_libraries(unit_tests PRIVATE comm_stack GTest::gtest_main)
target_include_directories(unit_tests PRIVATE "${CMAKE_SOURCE_DIR}/src")
gtest_discover_tests(unit_tests)

# ── Integration tests ────────────────────────────────────────────────────────
add_executable(integration_tests
    integration/test_client_server.cpp
)
target_link_libraries(integration_tests PRIVATE comm_stack GTest::gtest_main)
target_include_directories(integration_tests PRIVATE "${CMAKE_SOURCE_DIR}/src")
gtest_discover_tests(integration_tests)
