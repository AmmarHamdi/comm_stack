# ─────────────────────────────────────────────────────────────────
# Third-party libraries
# Strategy:
#   Linux   → FetchContent (network available)
#   Windows → reuse pre-placed sources in third_party/ (offline)
# ─────────────────────────────────────────────────────────────────

set(THIRD_PARTY_DIR "${CMAKE_SOURCE_DIR}/third_party")

include(FetchContent)

# ── cxxopts ──────────────────────────────────────────────────────
set(_CXXOPTS_LOCAL "${THIRD_PARTY_DIR}/cxxopts")

if(EXISTS "${_CXXOPTS_LOCAL}/CMakeLists.txt")
    message(STATUS "cxxopts: using local copy at ${_CXXOPTS_LOCAL}")
    add_subdirectory("${_CXXOPTS_LOCAL}" "${CMAKE_BINARY_DIR}/third_party/cxxopts")
else()
    if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
        message(FATAL_ERROR
            "cxxopts not found in ${_CXXOPTS_LOCAL}\n"
            "On Windows (offline) you must pre-place the cxxopts sources there.\n"
            "On a networked Linux machine run:\n"
            "  git clone --depth=1 -b v3.1.1 https://github.com/jarro2783/cxxopts third_party/cxxopts")
    endif()

    message(STATUS "cxxopts: fetching from GitHub")
    FetchContent_Declare(
        cxxopts
        GIT_REPOSITORY https://github.com/jarro2783/cxxopts.git
        GIT_TAG        v3.1.1
        SOURCE_DIR     "${_CXXOPTS_LOCAL}"
    )
    FetchContent_MakeAvailable(cxxopts)
endif()
