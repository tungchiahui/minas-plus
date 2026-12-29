find_package(Qt6 6.4 REQUIRED COMPONENTS Qml Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.4)
qt_add_executable(minas WIN32 main.cpp)
minas_configure_target(minas)
target_link_libraries(minas PRIVATE minas_core minas_ipc Qt6::Quick Qt6::QuickControls2)
target_link_libraries(minas PRIVATE minas_storage)
set_source_files_properties(AppTheme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(minas
    URI MiNAS
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    QML_FILES AppTheme.qml EmptyState.qml Main.qml NavigationRail.qml PageHeader.qml
        StatusBanner.qml StorageArt.qml
    SOURCES app_view_model.hpp app_view_model.cpp device_catalog_view_model.hpp
        device_catalog_view_model.cpp
)
