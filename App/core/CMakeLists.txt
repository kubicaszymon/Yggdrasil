qt_add_executable(core
        main.cc
        plugin_list.h
        plugin_list.cc
        tray.h
        tray.cc
        window_mask.h
)

# "core" is only our name for it, the user sees Yggdrasil
set_target_properties(core PROPERTIES
        OUTPUT_NAME Yggdrasil
        WIN32_EXECUTABLE TRUE
)

# one shared object with colors instead of a new one in every file
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(core
        URI Yggdrasil.Core
        QML_FILES
            qml/GrowAnimation.qml
            qml/IconButton.qml
            qml/Main.qml
            qml/PageHeader.qml
            qml/PluginRow.qml
            qml/PluginTree.qml
            qml/SettingsPage.qml
            qml/TextButton.qml
            qml/Theme.qml
        RESOURCES
            assets/yggdrasil.ico
            assets/fonts/AlegreyaSans-Bold.ttf
            assets/fonts/AlegreyaSans-Regular.ttf
            assets/fonts/Grenze-Bold.ttf
            assets/icons/back.svg
            assets/icons/gear.svg
            assets/icons/hide.svg
            assets/icons/refresh.svg
)

# icon of the .exe file
if(WIN32)
    target_sources(core PRIVATE app.rc)
endif()

target_include_directories(core PRIVATE ${PROJECT_SOURCE_DIR})

target_link_libraries(core PRIVATE
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Svg
        Qt6::Widgets
)

# copy the Qt libraries next to the program, it does not start without them
if(WIN32)
    add_custom_command(TARGET core POST_BUILD
            COMMAND Qt6::windeployqt
                --verbose 0
                --no-translations
                --no-compiler-runtime
                --qmldir ${CMAKE_CURRENT_SOURCE_DIR}/qml
                $<TARGET_FILE:core>
            VERBATIM
    )
endif()
