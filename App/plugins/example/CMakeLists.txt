qt_add_executable(example
        main.cc
        trouble.h
)

set_target_properties(example PROPERTIES WIN32_EXECUTABLE TRUE)

qt_add_qml_module(example
        URI Yggdrasil.Example
        QML_FILES qml/Main.qml
)

target_link_libraries(example PRIVATE common Qt6::Quick)
deploy_qt(example)

# building the core builds its plugins too
add_dependencies(core example)
