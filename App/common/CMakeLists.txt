# code used by the core and by the plugins
add_library(common STATIC
        acquisition_connection.h
        acquisition_connection.cc
        core_connection.h
        core_connection.cc
        messages.h
        messages.cc
        stream_data.h
        stream_data.cc
)

target_include_directories(common PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(common PUBLIC Qt6::Network)

add_subdirectory(ui)
