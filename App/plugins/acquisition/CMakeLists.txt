qt_add_executable(acquisition main.cc)

set_target_properties(acquisition PROPERTIES WIN32_EXECUTABLE TRUE)

qt_add_qml_module(acquisition
        URI Yggdrasil.Acquisition
        DEPENDENCIES TARGET ui
        QML_FILES qml/Main.qml
        RESOURCES assets/acquisition.ico
)

# icon of the .exe file
if(WIN32)
    target_sources(acquisition PRIVATE app.rc)
endif()

target_link_libraries(acquisition PRIVATE
        common
        ui
        LSL::lsl
        Qt6::Quick
        Qt6::Widgets
)
deploy_qt(acquisition)

# building the core builds its plugins too
add_dependencies(core acquisition)
