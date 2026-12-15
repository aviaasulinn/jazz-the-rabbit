cmake_minimum_required (VERSION 3.26)

project (oop2_project)
set (MY_AUTHORS "AVIA_ASULIN-SHIRA_ACHIKAM-SHIREL_AMAR")

include (cmake/CompilerSettings.cmake)

add_executable (${CMAKE_PROJECT_NAME})

target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE $<$<CONFIG:DEBUG>:-fsanitize=address>)
if (NOT MSVC)
    target_link_options(${CMAKE_PROJECT_NAME} PRIVATE $<$<CONFIG:DEBUG>:-fsanitize=address>)
endif()

add_subdirectory (include)
add_subdirectory (src)
add_subdirectory (resources)

# Copy the level files next to the executable on every build, so the game finds
# levels/levels.txt at runtime and your edits take effect immediately. This is a
# custom target (not a POST_BUILD step) so it also runs when only a level file
# changed and the executable itself didn't need relinking.
add_custom_target (copy_levels ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/levels ${CMAKE_BINARY_DIR}/levels)
add_dependencies (${CMAKE_PROJECT_NAME} copy_levels)

include (cmake/Zip.cmake)

set (SFML_LOCATION "C:/SFML/SFML-3.0.0")
set (SFML_DIR "${SFML_LOCATION}/lib/cmake/SFML")

find_package (SFML 3.0 COMPONENTS Graphics Main Audio REQUIRED)

include (cmake/SFML.cmake)
