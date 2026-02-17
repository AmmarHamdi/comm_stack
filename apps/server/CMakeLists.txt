add_executable(comm_server main.cpp)

target_link_libraries(comm_server
    PRIVATE comm_stack
    PRIVATE cxxopts
    PRIVATE CommCompilerOptions
)
