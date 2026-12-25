# look shared by all programs with a window: colors, font, buttons, tray icon
# such a program links ui and names it in DEPENDENCIES of its QML module
qt_add_library(ui STATIC
        app_font.h
        app_font.cc
        tray.h
        tray.cc
)

# one shared object with colors instead of a new one in every file
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(ui
        URI Yggdrasil.Ui
        # the tools of Qt look for a folder with the same name as the URI
        OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/Yggdrasil/Ui
        QML_FILES
            qml/FocusRing.qml
            qml/IconButton.qml
            qml/InputField.qml
            qml/NumberField.qml
            qml/OptionSwitch.qml
            qml/TextButton.qml
            qml/Theme.qml
            qml/ValueRow.qml
        RESOURCES
            assets/fonts/AlegreyaSans-Bold.ttf
            assets/fonts/AlegreyaSans-Regular.ttf
)

target_include_directories(ui PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(ui PRIVATE Qt6::Quick Qt6::Widgets)
