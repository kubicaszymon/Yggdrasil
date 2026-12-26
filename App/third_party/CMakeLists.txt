# Libraries of other authors, the same copies as in EEG. When a copy is
# missing, CMake downloads the same version.
include(FetchContent)

# there is no Qt code in these libraries
set(CMAKE_AUTOMOC OFF)
set(CMAKE_AUTOUIC OFF)

# liblsl needs the files of pugixml, without this copy it downloads them itself
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/lsl_pugixml/src/pugixml.cpp)
    FetchContent_Declare(lsl_pugixml
            SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/lsl_pugixml
            # no such folder, so CMake does not build pugixml on its own
            SOURCE_SUBDIR no-cmake-project-just-download
    )
endif()

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/liblsl/CMakeLists.txt)
    FetchContent_Declare(liblsl
            SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/liblsl
            SYSTEM
    )
else()
    FetchContent_Declare(liblsl
            GIT_REPOSITORY https://github.com/sccn/liblsl.git
            GIT_TAG v1.18.0.b7
            GIT_SHALLOW TRUE
            SYSTEM
    )
endif()
FetchContent_MakeAvailable(liblsl)
