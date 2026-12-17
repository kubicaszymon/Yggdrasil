add_library(libperun32 STATIC
        api/libperun32.h
        source/libperun32.cpp
        include/definitions.h
        include/commands.h
        source/perun32.cpp
        include/perun32.h
        source/IsoStream.cpp
        include/IsoStream.h
        source/EegParser.cpp
        include/EegParser.h
        include/ImpedanceCalculator.h
        source/ImpedanceCalculator.cpp
)

include(FetchContent)

set(LIBUSB_LOCAL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libusb-cmake")

if(EXISTS "${LIBUSB_LOCAL_DIR}/CMakeLists.txt")
    FetchContent_Declare(
            libusb
            SOURCE_DIR
            "${LIBUSB_LOCAL_DIR}"
    )
else()
    FetchContent_Declare(
            libusb
            GIT_REPOSITORY https://github.com/libusb/libusb-cmake.git
            GIT_TAG bea6567b63796ab27c1c33257d230284fb2d8316
            # download into third_party so next builds work offline
            SOURCE_DIR "${LIBUSB_LOCAL_DIR}"
    )
endif()
FetchContent_MakeAvailable(libusb)

target_link_libraries(libperun32 PRIVATE usb-1.0)

target_include_directories(libperun32
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/api
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
)

