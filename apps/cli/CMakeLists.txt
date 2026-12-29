add_executable(minas-cli main.cpp)
minas_configure_target(minas-cli)
target_link_libraries(minas-cli PRIVATE minas_core Qt6::Core)
