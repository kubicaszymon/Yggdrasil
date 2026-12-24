# The core reads plugin.json from the folder "plugins" next to the program.
# Programs of plugins lie next to the core.
foreach(plugin example lsl recorder viewer)
    configure_file(
            ${plugin}/plugin.json
            ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/plugins/${plugin}/plugin.json
            COPYONLY
    )
endforeach()

# the other plugins have no programs yet
add_subdirectory(example)
