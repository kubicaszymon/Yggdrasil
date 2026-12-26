# plain LSL stream for tests, a ready example of the LSL authors
get_target_property(liblsl_dir lsl SOURCE_DIR)
add_executable(test_stream ${liblsl_dir}/examples/SendStringMarkers.cpp)
set_target_properties(test_stream PROPERTIES OUTPUT_NAME TestStream)
target_link_libraries(test_stream PRIVATE LSL::lsl)

# building the core builds this program too
add_dependencies(core test_stream)
