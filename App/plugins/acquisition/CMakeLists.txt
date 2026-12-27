qt_add_executable(acquisition
        agent_connection.h
        agent_connection.cc
        data_connection.h
        data_connection.cc
        data_server.h
        data_server.cc
        electrode_places.h
        electrode_places.cc
        lsl_messages.h
        lsl_messages.cc
        lsl_stream.h
        lsl_stream.cc
        main.cc
        network_search.h
        network_search.cc
        saved_sources.h
        saved_sources.cc
        setting.h
        setting.cc
        settings_file.h
        shutdown.h
        shutdown.cc
        source.h
        source.cc
        source_finder.h
        source_finder.cc
        source_list.h
        source_list.cc
        stream_memory.h
        stream_memory.cc
        stream_receiver.h
        stream_receiver.cc
        window_layout.h
        window_layout.cc
)

set_target_properties(acquisition PROPERTIES WIN32_EXECUTABLE TRUE)

qt_add_qml_module(acquisition
        URI Yggdrasil.Acquisition
        DEPENDENCIES TARGET ui
        QML_FILES
            qml/AddressPage.qml
            qml/Electrode.qml
            qml/HeadMap.qml
            qml/HeadOutline.qml
            qml/ListRow.qml
            qml/Main.qml
            qml/OptionButton.qml
            qml/OptionGrid.qml
            qml/PageTitle.qml
            qml/ScrollColumn.qml
            qml/SettingSection.qml
            qml/SettingsPage.qml
            qml/ShutdownWindow.qml
            qml/SmallIconButton.qml
            qml/SourceBar.qml
            qml/SourceDetails.qml
            qml/SourceRow.qml
            qml/SourceSummary.qml
            qml/StartStop.qml
            qml/ViewSwitch.qml
        RESOURCES
            assets/acquisition.ico
            assets/icons/add.svg
            assets/icons/back.svg
            assets/icons/gear.svg
            assets/icons/head.svg
            assets/icons/put_back.svg
            assets/icons/refresh.svg
            assets/icons/remove.svg
            assets/icons/take_out.svg
            assets/icons/tiles.svg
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
        Qt6::Svg
        Qt6::Widgets
)
deploy_qt(acquisition)

# building the core builds its plugins too
add_dependencies(core acquisition)
