add_library(minas_core STATIC src/storage_entities.cpp src/version.cpp)
minas_configure_target(minas_core)
target_include_directories(minas_core PUBLIC include)
target_compile_definitions(minas_core PRIVATE MINAS_VERSION="${PROJECT_VERSION}")
