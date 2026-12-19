foreach(test_name test_keyboard test_charset)
    add_executable(${test_name} ${test_name}.c)
    target_link_libraries(${test_name} PRIVATE gemkbd gemtext)
    target_compile_options(${test_name} PRIVATE -Wall -Wextra -pedantic
        -UNDEBUG $<$<CONFIG:Debug>:-g;-fsanitize=address,undefined>)
    target_link_options(${test_name} PRIVATE
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
    add_test(NAME ${test_name} COMMAND ${test_name})
    set_tests_properties(${test_name} PROPERTIES LABELS unit
        ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0")
endforeach()

# gemctl edits in Atari and UTF-8 modes (no display needed).
add_executable(test_text_edit test_text_edit.c
    ${PROJECT_SOURCE_DIR}/lib/gemctl/text_edit.c)
target_include_directories(test_text_edit PRIVATE
    ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/lib/gemctl)
target_link_libraries(test_text_edit PRIVATE gemtext)
target_compile_options(test_text_edit PRIVATE -Wall -Wextra -pedantic
    -UNDEBUG $<$<CONFIG:Debug>:-g;-fsanitize=address,undefined>)
target_link_options(test_text_edit PRIVATE
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
add_test(NAME test_text_edit COMMAND test_text_edit)
set_tests_properties(test_text_edit PROPERTIES LABELS unit
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0")
