qt_add_executable(viewer
        main.cc
        source_groups.h
        source_groups.cc
        stream_text.h
        stream_text.cc
        window_place.h
        window_place.cc
)

set_target_properties(viewer PROPERTIES WIN32_EXECUTABLE TRUE)

qt_add_qml_module(viewer
        URI Yggdrasil.Viewer
        DEPENDENCIES TARGET ui
        QML_FILES
            qml/GroupBar.qml
            qml/Main.qml
            qml/SourceGroup.qml
            qml/SourceLine.qml
        RESOURCES
            assets/display.ico
            assets/icons/down.svg
)

# icon of the .exe file
if(WIN32)
    target_sources(viewer PRIVATE app.rc)
endif()

target_link_libraries(viewer PRIVATE common ui Qt6::Quick Qt6::Svg)
deploy_qt(viewer)

# building the core builds its plugins too
add_dependencies(core viewer)
