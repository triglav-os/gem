# The Network settings backend, against a recording stand-in for nmcli.
add_executable(test_network test_network.c
    ${PROJECT_SOURCE_DIR}/src/apps/network/nm.c
    ${PROJECT_SOURCE_DIR}/src/apps/network/nm_parse.c)
target_include_directories(test_network PRIVATE
    ${PROJECT_SOURCE_DIR}/src/apps/network)
target_compile_options(test_network PRIVATE -Wall -Wextra -pedantic -UNDEBUG
    $<$<CONFIG:Debug>:-g;-fsanitize=address,undefined>)
target_link_options(test_network PRIVATE
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>)

add_test(NAME test_network COMMAND test_network)
set_tests_properties(test_network PROPERTIES LABELS unit
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0")
