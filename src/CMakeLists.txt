add_library(comm_stack STATIC
    message/MessageFramer.cpp
    message/MessageSerializer.cpp
    message/MessageValidator.cpp
    transport/SslContextFactory.cpp
    transport/TlsSession.cpp
    transport/AsioTlsClient.cpp
    transport/AsioTlsServer.cpp
    connection/HeartbeatManager.cpp
    connection/ReconnectPolicy.cpp
    comm/TlsClient.cpp
    comm/TlsServer.cpp
)

target_include_directories(comm_stack
    PUBLIC  "${CMAKE_CURRENT_SOURCE_DIR}/api"   # only public headers exported
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}"       # internals
)

target_link_libraries(comm_stack
    PRIVATE Boost::CommDeps
    PRIVATE OpenSSL::SSL
    PRIVATE OpenSSL::Crypto
    PUBLIC  CommCompilerOptions
)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(Threads REQUIRED)
    target_link_libraries(comm_stack PRIVATE Threads::Threads)
endif()
