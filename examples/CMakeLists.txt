# CMAKE Modules
set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../cmake")

# Dependencies
find_package(pntr REQUIRED)
find_package(pntr_app REQUIRED)
find_package(pntr_tcl REQUIRED)
find_package(nuklear_tcl REQUIRED)
if (PNTR_NUKLEAR_BUILD_EXAMPLES_RAYLIB)
    find_package(raylib QUIET)
endif()

# The math library is separate from libc everywhere but MSVC.
set(example_libraries pntr pntr_app pntr_tcl pntr_nuklear nuklear_tcl)
if (NOT MSVC)
    list(APPEND example_libraries m)
endif()

# Iterate through each .c file
file(GLOB sources ${CMAKE_CURRENT_SOURCE_DIR}/*.c)
list(APPEND example_sources ${sources})

# Do each example
foreach (example_source ${example_sources})
    # Create the basename for the example
    get_filename_component(example_name ${example_source} NAME)

    set(example_source_source ${example_source})
    string(REPLACE ".c" "" example_name ${example_name})

    # Targets built for this example, collected so the standard and warning
    # flags below are applied identically to every variant.
    set(example_targets)

    # raylib
    if (PNTR_NUKLEAR_BUILD_EXAMPLES_RAYLIB)
        set(example_name_raylib ${example_name}_raylib)

        add_executable(${example_name_raylib}
            ${example_source_source}
        )
        target_link_libraries(${example_name_raylib} PUBLIC raylib ${example_libraries})
        target_compile_definitions(${example_name_raylib} PUBLIC PNTR_APP_RAYLIB)
        list(APPEND example_targets ${example_name_raylib})
    endif()

    # CLI
    if (PNTR_NUKLEAR_BUILD_EXAMPLES_CLI AND NOT EMSCRIPTEN)
        set(example_name_cli ${example_name}_cli)

        add_executable(${example_name_cli}
            ${example_source_source}
        )
        target_link_libraries(${example_name_cli} PUBLIC ${example_libraries})
        target_compile_definitions(${example_name_cli} PUBLIC PNTR_APP_CLI)
        list(APPEND example_targets ${example_name_cli})
    endif()

    # Web
    if (PNTR_NUKLEAR_BUILD_EXAMPLES_WEB AND EMSCRIPTEN)
        set(example_name_web ${example_name}_web)

        add_executable(${example_name_web}
            ${example_source_source}
        )
        target_link_libraries(${example_name_web} PUBLIC ${example_libraries})
        target_compile_definitions(${example_name_web} PUBLIC PNTR_APP_WEB)
        set_target_properties(${example_name_web} PROPERTIES OUTPUT_NAME ${example_name} SUFFIX ".html")
        target_link_options(${example_name_web} PRIVATE
            -sALLOW_MEMORY_GROWTH
            "SHELL:--preload-file ${CMAKE_CURRENT_SOURCE_DIR}/resources@/resources"
            "SHELL:--shell-file ${CMAKE_CURRENT_SOURCE_DIR}/web.html"
        )
        set_property(TARGET ${example_name_web} APPEND PROPERTY LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/web.html)
        list(APPEND example_targets ${example_name_web})
    endif()

    # C99 Standard and warnings, matching the test target. Warnings are not
    # errors here: the vendored Nuklear demo code should never block a build.
    foreach (example_target ${example_targets})
        set_property(TARGET ${example_target} PROPERTY C_STANDARD 99)
        set_property(TARGET ${example_target} PROPERTY C_STANDARD_REQUIRED TRUE)

        if(MSVC)
            target_compile_options(${example_target} PRIVATE /W4)
        else()
            target_compile_options(${example_target} PRIVATE -Wall -Wextra)
        endif()

        # Load resources by absolute path on desktop so the examples run from any
        # directory. Emscripten keeps the default relative "resources/" path.
        if (NOT EMSCRIPTEN)
            target_compile_definitions(${example_target} PRIVATE "RESOURCES_PATH=\"${CMAKE_CURRENT_BINARY_DIR}/resources/\"")
        endif()
    endforeach ()

endforeach ()

# Resources
file(GLOB resources resources/*)
set(examples_resources)
list(APPEND examples_resources ${resources})
file(COPY ${examples_resources} DESTINATION "resources/")
