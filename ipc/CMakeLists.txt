add_library(minas_ipc STATIC
    include/minas/ipc/local_rpc_client.hpp
    include/minas/ipc/local_rpc_server.hpp
    src/local_rpc_client.cpp
    src/local_rpc_server.cpp
    src/rpc_protocol.cpp
)
minas_configure_target(minas_ipc)
set_target_properties(minas_ipc PROPERTIES AUTOMOC ON)
target_include_directories(minas_ipc PUBLIC include)
target_link_libraries(minas_ipc PUBLIC Qt6::Core Qt6::Network)
