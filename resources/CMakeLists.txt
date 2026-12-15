# Copy assets (textures + fonts) next to the executable so the game finds them
# at runtime. This is a custom target (ALL) so it runs on every build — newly
# added files are picked up automatically, without re-running CMake configure.
add_custom_target (copy_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/textures ${CMAKE_BINARY_DIR}/resources/textures
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/fonts ${CMAKE_BINARY_DIR}/resources/fonts
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/sounds ${CMAKE_BINARY_DIR}/resources/sounds)
add_dependencies (${CMAKE_PROJECT_NAME} copy_assets)
