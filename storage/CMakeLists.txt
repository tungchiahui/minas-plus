find_package(Qt6 6.4 REQUIRED COMPONENTS Core Sql)

add_library(minas_storage STATIC
    src/credential_store.cpp
    src/device_repository.cpp
    src/preferences.cpp
)
minas_configure_target(minas_storage)
target_include_directories(minas_storage PUBLIC include)
target_link_libraries(minas_storage PUBLIC minas_core Qt6::Core Qt6::Sql)
if(WIN32)
    target_link_libraries(minas_storage PRIVATE Advapi32)
endif()
