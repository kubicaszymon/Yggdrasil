# code used by the core and by the plugins
add_library(common STATIC
        core_connection.h
        core_connection.cc
        messages.h
        messages.cc
)

target_include_directories(common PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(common PUBLIC Qt6::Network)

add_subdirectory(ui)
