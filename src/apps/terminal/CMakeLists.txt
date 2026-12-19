# The Terminal application is shared with the demo19 acceptance scenario.
add_executable(terminal main.c screen.c draw.c vt100.c)
target_link_libraries(terminal PRIVATE gem gemtext)
target_compile_options(terminal PRIVATE -Wall -Wextra -pedantic
    $<$<CONFIG:Debug>:-g;-fsanitize=address,undefined>)
target_link_options(terminal PRIVATE $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
set_target_properties(terminal PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${GEM_APPS_DIR})
