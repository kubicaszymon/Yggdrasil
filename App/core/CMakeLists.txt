qt_add_executable(core
        core_settings.h
        core_settings.cc
        kill_process.h
        kill_process.cc
        log.h
        log.cc
        main.cc
        plugin.h
        plugin.cc
        plugin_list.h
        plugin_list.cc
        plugin_options.h
        plugin_options.cc
        plugin_server.h
        plugin_server.cc
        settings_file.h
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
            qml/CellBody.qml
            qml/FocusRing.qml
            qml/GrowAnimation.qml
            qml/IconButton.qml
            qml/Main.qml
            qml/NumberField.qml
            qml/OptionSwitch.qml
            qml/PageHeader.qml
            qml/PluginPage.qml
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
)

# icon of the .exe file
if(WIN32)
    target_sources(core PRIVATE app.rc)
endif()

target_link_libraries(core PRIVATE
        common
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Svg
        Qt6::Widgets
)

deploy_qt(core)
