add_executable(perun32-lsl-daemon
        main.cpp
        source/Parser.cpp
        include/Parser.h
        source/Streamer.cpp
        include/Streamer.h
        source/Publisher.cpp
        include/Publisher.h
)

include(FetchContent)

# every dependency: use third_party copy if present, otherwise download it there

# inih (ini parser)
set(INIH_LOCAL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/inih")

if(EXISTS "${INIH_LOCAL_DIR}/ini.c")
    FetchContent_Declare(
            inih
            SOURCE_DIR
            "${INIH_LOCAL_DIR}"
    )
else()
    FetchContent_Declare(
            inih
            GIT_REPOSITORY https://github.com/benhoyt/inih.git
            GIT_TAG r63
            GIT_SHALLOW TRUE
            SOURCE_DIR "${INIH_LOCAL_DIR}"
    )
endif()
# inih has no CMakeLists.txt, so this only downloads it
FetchContent_MakeAvailable(inih)

target_sources(perun32-lsl-daemon PRIVATE
        ${INIH_LOCAL_DIR}/ini.c
        ${INIH_LOCAL_DIR}/cpp/INIReader.cpp
)

# pugixml (needed by liblsl)
set(PUGIXML_LOCAL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lsl_pugixml")

# declared before liblsl, so liblsl uses this one instead of its own
if(EXISTS "${PUGIXML_LOCAL_DIR}/src/pugixml.cpp")
    FetchContent_Declare(
            lsl_pugixml
            SOURCE_SUBDIR "no-cmake-project-just-download"
            SOURCE_DIR
            "${PUGIXML_LOCAL_DIR}"
    )
else()
    FetchContent_Declare(
            lsl_pugixml
            GIT_REPOSITORY https://github.com/zeux/pugixml.git
            GIT_TAG v1.15
            GIT_SHALLOW TRUE
            SOURCE_SUBDIR "no-cmake-project-just-download"
            SOURCE_DIR "${PUGIXML_LOCAL_DIR}"
    )
endif()

# liblsl
set(LSL_LOCAL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/liblsl")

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
            SOURCE_DIR "${LSL_LOCAL_DIR}"
    )
endif()
FetchContent_MakeAvailable(liblsl)

target_link_libraries(perun32-lsl-daemon PRIVATE libperun32 LSL::lsl)
