find_package(Qt6 6.4 REQUIRED COMPONENTS Qml Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.4)
qt_add_executable(minas WIN32 main.cpp)
minas_configure_target(minas)
target_link_libraries(minas PRIVATE minas_core Qt6::Quick Qt6::QuickControls2)
qt_add_qml_module(minas
    URI MiNAS
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    QML_FILES Main.qml StorageArt.qml
    SOURCES app_view_model.hpp app_view_model.cpp
)
