add_executable(perun32-lsl-daemon
        main.cpp

        # 3rdparty ini parser for cpp
        third_party/inih/ini.c
        third_party/inih/cpp/INIReader.cpp

        source/Parser.cpp
        include/Parser.h
        source/Streamer.cpp
        include/Streamer.h
        source/Publisher.cpp
        include/Publisher.h
)

include(FetchContent)

set(LSL_LOCAL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/liblsl")
set(PUGIXML_LOCAL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lsl_pugixml")

if(EXISTS "${PUGIXML_LOCAL_DIR}")
    set(FETCHCONTENT_SOURCE_DIR_LSL_PUGIXML "${PUGIXML_LOCAL_DIR}" CACHE PATH "" FORCE)
endif()

if(EXISTS "${LSL_LOCAL_DIR}/CMakeLists.txt")
    FetchContent_Declare(
            liblsl
            SOURCE_DIR
            "${LSL_LOCAL_DIR}")
else()
    FetchContent_Declare(
            liblsl
            GIT_REPOSITORY https://github.com/sccn/liblsl.git
            GIT_TAG v1.18.0.b7
            GIT_SHALLOW TRUE
    )
endif()
FetchContent_MakeAvailable(liblsl)

target_link_libraries(perun32-lsl-daemon PRIVATE libperun32 LSL::lsl)