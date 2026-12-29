add_executable(minas-daemon main.cpp)
minas_configure_target(minas-daemon)
target_link_libraries(minas-daemon PRIVATE minas_core Qt6::Core)
