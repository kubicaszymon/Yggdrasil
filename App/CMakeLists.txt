cmake_minimum_required(VERSION 3.25)
project(Yggdrasil LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# default folder of the Qt installer, CMAKE_PREFIX_PATH can point elsewhere
if(MSVC)
    list(APPEND CMAKE_PREFIX_PATH C:/Qt/6.12.1/msvc2022_64)
endif()

find_package(Qt6 6.12 REQUIRED COMPONENTS
        Network
        Quick
        QuickControls2
        Svg
        Widgets
)
qt_standard_project_setup(REQUIRES 6.12)

# the core and the plugins land in one folder with one copy of Qt
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# copies the Qt libraries next to a program, it does not start without them
set_property(GLOBAL PROPERTY JOB_POOLS deploy=1)
function(deploy_qt target)
    if(WIN32)
        add_custom_command(TARGET ${target} POST_BUILD
                COMMAND Qt6::windeployqt
                    --verbose 0
                    --no-translations
                    --no-compiler-runtime
                    --qmldir ${CMAKE_CURRENT_SOURCE_DIR}/qml
                    --qmldir ${PROJECT_SOURCE_DIR}/common/ui/qml
                    $<TARGET_FILE:${target}>
                VERBATIM
        )
        # two programs must not copy to the same folder at the same time
        set_target_properties(${target} PROPERTIES JOB_POOL_LINK deploy)
    endif()
endfunction()

add_subdirectory(third_party)
add_subdirectory(common)
add_subdirectory(core)
add_subdirectory(plugins)
add_subdirectory(tools/test_device)
add_subdirectory(tools/test_stream)
