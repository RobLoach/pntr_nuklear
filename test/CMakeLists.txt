# Add the cmake module path
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${CMAKE_CURRENT_SOURCE_DIR}/../cmake)

find_package(pntr REQUIRED)
find_package(pntr_app REQUIRED)

# pntr_nuklear_test
# pntr_nuklear_test_header.c includes pntr_nuklear.h without
# PNTR_NUKLEAR_IMPLEMENTATION, so a missing public declaration is caught.
add_executable(pntr_nuklear_test
    pntr_nuklear_test.c
    pntr_nuklear_test_header.c
)
target_link_libraries(pntr_nuklear_test PUBLIC
    pntr
    pntr_nuklear
)

# The tracked renders to compare against, readable from any working directory.
target_compile_definitions(pntr_nuklear_test PRIVATE
    PNTR_NUKLEAR_TEST_EXPECTED="${CMAKE_CURRENT_SOURCE_DIR}/pntr_nuklear_test.png"
    PNTR_NUKLEAR_TEST_EXPECTED_SCALE2="${CMAKE_CURRENT_SOURCE_DIR}/pntr_nuklear_test_scale2.png"
)

# pntr_nuklear_test_input
# Drives pntr_nuklear_update() through pntr_app's CLI platform, without a terminal.
add_executable(pntr_nuklear_test_input
    pntr_nuklear_test_input.c
)
target_link_libraries(pntr_nuklear_test_input PUBLIC
    pntr
    pntr_app
    pntr_nuklear
)

# pntr_nuklear_test_keychar
# Overrides PNTR_NUKLEAR_KEY_CHAR() to type a character past ASCII.
add_executable(pntr_nuklear_test_keychar
    pntr_nuklear_test_keychar.c
)
target_link_libraries(pntr_nuklear_test_keychar PUBLIC
    pntr
    pntr_app
    pntr_nuklear
)

# pntr_nuklear_test_utf8
# pntr built with PNTR_ENABLE_UTF8, which counts text in characters rather than bytes.
add_executable(pntr_nuklear_test_utf8
    pntr_nuklear_test_utf8.c
)
target_link_libraries(pntr_nuklear_test_utf8 PUBLIC
    pntr
    pntr_nuklear
)

# C99 Standard, with every warning an error.
foreach (test_target pntr_nuklear_test pntr_nuklear_test_input pntr_nuklear_test_keychar pntr_nuklear_test_utf8)
    set_property(TARGET ${test_target} PROPERTY C_STANDARD 99)
    set_property(TARGET ${test_target} PROPERTY C_STANDARD_REQUIRED TRUE)
    set_property(TARGET ${test_target} PROPERTY COMPILE_WARNING_AS_ERROR ON)

    if(MSVC)
        target_compile_options(${test_target} PRIVATE /W4 /WX)
    else()
        target_compile_options(${test_target} PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wsign-conversion)
    endif()
endforeach ()

# Set up the test
add_test(NAME pntr_nuklear_test COMMAND pntr_nuklear_test)
add_test(NAME pntr_nuklear_test_input COMMAND pntr_nuklear_test_input)
add_test(NAME pntr_nuklear_test_keychar COMMAND pntr_nuklear_test_keychar)
add_test(NAME pntr_nuklear_test_utf8 COMMAND pntr_nuklear_test_utf8)

# The examples, driven by Tcl scripts through pntr_app's TCL platform.
list(APPEND CMAKE_MODULE_PATH ${pntr_app_SOURCE_DIR}/cmake)
find_package(pntr_tcl REQUIRED)
foreach (example demo example font image)
    set(example_target pntr_nuklear_${example}_tcl)
    add_executable(${example_target} ../examples/pntr_nuklear_${example}.c)
    target_link_libraries(${example_target} PRIVATE pntr pntr_app pntr_tcl pntr_nuklear)
    target_compile_definitions(${example_target} PRIVATE
        PNTR_APP_TCL
        RESOURCES_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../examples/resources/"
    )
    set_property(TARGET ${example_target} PROPERTY C_STANDARD 99)
endforeach ()

set(scripts ${CMAKE_CURRENT_SOURCE_DIR}/examples)
add_test(NAME pntr_nuklear_demo_drag COMMAND pntr_nuklear_demo_tcl ${scripts}/drag.tcl 200 22 700 300)
add_test(NAME pntr_nuklear_demo_sections COMMAND pntr_nuklear_demo_tcl ${scripts}/sections.tcl)
add_test(NAME pntr_nuklear_example_drag COMMAND pntr_nuklear_example_tcl ${scripts}/drag.tcl 150 30 400 200)
add_test(NAME pntr_nuklear_example_click COMMAND pntr_nuklear_example_tcl ${scripts}/click.tcl)
set_tests_properties(pntr_nuklear_example_click PROPERTIES PASS_REGULAR_EXPRESSION "Button Pressed!")
add_test(NAME pntr_nuklear_font_drag COMMAND pntr_nuklear_font_tcl ${scripts}/drag.tcl 300 60 800 300)
add_test(NAME pntr_nuklear_image_drag COMMAND pntr_nuklear_image_tcl ${scripts}/drag.tcl 200 30 500 200)
