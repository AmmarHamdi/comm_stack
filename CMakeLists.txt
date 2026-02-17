cmake_minimum_required(VERSION 3.22)
project(CommStack LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(cmake/CompilerOptions.cmake)
include(cmake/BoostConfig.cmake)
include(cmake/ThirdParty.cmake)

add_subdirectory(src)
add_subdirectory(apps/client)
add_subdirectory(apps/server)

option(BUILD_TESTS "Build unit and integration tests" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
