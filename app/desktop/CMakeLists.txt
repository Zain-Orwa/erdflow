# ERDFlow — Presentation layer (ADR-002 §5, ADR-003)
#
# The only target in the repository that links Qt.

qt_standard_project_setup()

qt_add_executable(erdflow_desktop
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.hpp)

target_link_libraries(erdflow_desktop PRIVATE
    Qt6::Widgets
    ERDFlow::Application
    ERDFlow::Warnings)

set_target_properties(erdflow_desktop PROPERTIES
    OUTPUT_NAME "ERDFlow"
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
    MACOSX_BUNDLE_BUNDLE_NAME "ERDFlow"
    MACOSX_BUNDLE_GUI_IDENTIFIER "app.erdflow.desktop"
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION})
