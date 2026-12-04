# Add the cmake module path
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${CMAKE_CURRENT_SOURCE_DIR}/../cmake)

find_package(pntr REQUIRED)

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

# The tracked render to compare against, readable from any working directory.
target_compile_definitions(pntr_nuklear_test PRIVATE PNTR_NUKLEAR_TEST_EXPECTED="${CMAKE_CURRENT_SOURCE_DIR}/pntr_nuklear_test.png")

# C99 Standard
set_property(TARGET pntr_nuklear_test PROPERTY C_STANDARD 99)
set_property(TARGET pntr_nuklear_test PROPERTY C_STANDARD_REQUIRED TRUE)
set_property(TARGET pntr_nuklear_test PROPERTY COMPILE_WARNING_AS_ERROR ON)

if(MSVC)
    target_compile_options(pntr_nuklear_test PRIVATE /W4 /WX)
else()
    target_compile_options(pntr_nuklear_test PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wsign-conversion)
endif()

# Set up the test
add_test(NAME pntr_nuklear_test COMMAND pntr_nuklear_test)
