# pretends to be a real device in the network, works also without the core
qt_add_executable(test_device
        agent.h
        agent.cc
        device.h
        device.cc
        main.cc
        process_pause.h
        process_pause.cc
        signal_sender.h
        signal_sender.cc
)

set_target_properties(test_device PROPERTIES
        OUTPUT_NAME TestDevice
        WIN32_EXECUTABLE TRUE
)

qt_add_qml_module(test_device
        URI Yggdrasil.TestDevice
        DEPENDENCIES TARGET ui
        QML_FILES qml/Main.qml
)

target_link_libraries(test_device PRIVATE
        common
        ui
        LSL::lsl
        Qt6::Quick
)

deploy_qt(test_device)

# building the core builds this program too
add_dependencies(core test_device)
