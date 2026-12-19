# Network settings: a GEM window that drives NetworkManager's nmcli.
add_executable(network network_app.c network_view.c nm.c nm_parse.c)
target_link_libraries(network PRIVATE gem gemctl)
set_target_properties(network PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${GEM_APPS_DIR})
target_compile_options(network PRIVATE -Wall -Wextra -pedantic
    $<$<CONFIG:Debug>:-g;-fsanitize=address,undefined>)
target_link_options(network PRIVATE
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
