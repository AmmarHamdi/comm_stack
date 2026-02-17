# ─────────────────────────────────────────────────────────────────
# Boost: locate pre-installed binaries. Never download or build.
# Run the appropriate script in scripts/ first.
# ─────────────────────────────────────────────────────────────────

get_filename_component(PROJECT_ROOT "${CMAKE_SOURCE_DIR}" ABSOLUTE)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(_BOOST_PLATFORM "linux")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(_BOOST_PLATFORM "windows")
else()
    message(FATAL_ERROR "Unsupported platform: ${CMAKE_SYSTEM_NAME}")
endif()

set(_BOOST_INSTALL_DIR
    "${PROJECT_ROOT}/external_lib/boost/install/${_BOOST_PLATFORM}")

if(NOT EXISTS "${_BOOST_INSTALL_DIR}/include")
    message(FATAL_ERROR
        "Boost install directory not found: ${_BOOST_INSTALL_DIR}\n"
        "Run the appropriate build script first:\n"
        "  Linux   : bash scripts/build_boost_linux.sh\n"
        "  Windows : .\\scripts\\build_boost_windows.ps1")
endif()

set(BOOST_ROOT         "${_BOOST_INSTALL_DIR}" CACHE PATH "Boost install root" FORCE)
set(Boost_NO_SYSTEM_PATHS ON)
set(Boost_USE_STATIC_LIBS   ON)
set(Boost_USE_MULTITHREADED ON)
set(Boost_USE_STATIC_RUNTIME OFF)

find_package(Boost 1.74 REQUIRED
    COMPONENTS system thread filesystem date_time regex chrono atomic)

message(STATUS "Boost version   : ${Boost_VERSION}")
message(STATUS "Boost include   : ${Boost_INCLUDE_DIRS}")
message(STATUS "Boost libraries : ${Boost_LIBRARIES}")

add_library(Boost::CommDeps INTERFACE IMPORTED)
target_include_directories(Boost::CommDeps INTERFACE ${Boost_INCLUDE_DIRS})
target_link_libraries(Boost::CommDeps INTERFACE ${Boost_LIBRARIES})
