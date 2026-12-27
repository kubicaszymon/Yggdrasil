# The core reads plugin.json from the folder "plugins" next to the program.
# Programs of plugins lie next to the core.
foreach(plugin acquisition example recorder viewer)
    configure_file(
            ${plugin}/plugin.json
            ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/plugins/${plugin}/plugin.json
            COPYONLY
    )
endforeach()

# the recorder has no program yet
add_subdirectory(acquisition)
add_subdirectory(example)
add_subdirectory(viewer)
