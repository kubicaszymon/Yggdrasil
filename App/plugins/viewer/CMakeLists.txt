qt_add_executable(viewer
        main.cc
        window_place.h
        window_place.cc
)

set_target_properties(viewer PROPERTIES WIN32_EXECUTABLE TRUE)

qt_add_qml_module(viewer
        URI Yggdrasil.Viewer
        DEPENDENCIES TARGET ui
        QML_FILES qml/Main.qml
        RESOURCES assets/display.ico
)

# icon of the .exe file
if(WIN32)
    target_sources(viewer PRIVATE app.rc)
endif()

target_link_libraries(viewer PRIVATE common ui Qt6::Quick)
deploy_qt(viewer)

# building the core builds its plugins too
add_dependencies(core viewer)
