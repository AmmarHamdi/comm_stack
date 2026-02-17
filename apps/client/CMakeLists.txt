add_executable(comm_client main.cpp)

target_link_libraries(comm_client
    PRIVATE comm_stack
    PRIVATE cxxopts
    PRIVATE CommCompilerOptions
)
