cmake_minimum_required(VERSION 3.25)
project(Yggdrasil LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# default folder of the Qt installer, CMAKE_PREFIX_PATH can point elsewhere
if(MSVC)
    list(APPEND CMAKE_PREFIX_PATH C:/Qt/6.12.1/msvc2022_64)
endif()

find_package(Qt6 6.12 REQUIRED COMPONENTS Quick QuickControls2 Svg Widgets)
qt_standard_project_setup(REQUIRES 6.12)

# built programs land in one folder
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_subdirectory(core)
add_subdirectory(plugins)
