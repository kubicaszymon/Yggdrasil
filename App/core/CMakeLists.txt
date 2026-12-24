qt_add_executable(core
        core_settings.h
        core_settings.cc
        kill_process.h
        kill_process.cc
        log.h
        log.cc
        main.cc
        main_screen.h
        main_screen.cc
        plugin.h
        plugin.cc
        plugin_list.h
        plugin_list.cc
        plugin_options.h
        plugin_options.cc
        plugin_server.h
        plugin_server.cc
        settings_file.h
        window_mask.h
)

# "core" is only our name for it, the user sees Yggdrasil
set_target_properties(core PROPERTIES
        OUTPUT_NAME Yggdrasil
        WIN32_EXECUTABLE TRUE
)

qt_add_qml_module(core
        URI Yggdrasil.Core
        DEPENDENCIES TARGET ui
        QML_FILES
            qml/CellBody.qml
            qml/GrowAnimation.qml
            qml/Main.qml
            qml/PageHeader.qml
            qml/PluginPage.qml
            qml/PluginRow.qml
            qml/PluginTree.qml
            qml/SettingsPage.qml
        RESOURCES
            assets/yggdrasil.ico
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
        ui
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Svg
        Qt6::Widgets
)

deploy_qt(core)
