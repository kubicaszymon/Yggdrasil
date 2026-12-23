# The core looks for plugins in the folder "plugins" next to the program.
# For now they have only plugin.json.
foreach(plugin lsl recorder viewer)
    configure_file(
            ${plugin}/plugin.json
            ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/plugins/${plugin}/plugin.json
            COPYONLY
    )
endforeach()
