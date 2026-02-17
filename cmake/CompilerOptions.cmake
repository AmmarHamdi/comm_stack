add_library(CommCompilerOptions INTERFACE)

if(MSVC)
    target_compile_options(CommCompilerOptions INTERFACE
        /W4 /WX /permissive- /Zc:__cplusplus
        /wd4100   # unreferenced formal parameter
    )
    target_compile_definitions(CommCompilerOptions INTERFACE
        _WIN32_WINNT=0x0601
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )
else()
    target_compile_options(CommCompilerOptions INTERFACE
        -Wall -Wextra -Werror -Wpedantic
        -Wno-unused-parameter
    )
endif()

find_package(OpenSSL REQUIRED)
message(STATUS "OpenSSL version : ${OPENSSL_VERSION}")
