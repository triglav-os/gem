add_subdirectory(vdi)
add_subdirectory(headers)
add_subdirectory(protocol)
add_subdirectory(shell)
add_subdirectory(trash)
add_subdirectory(terminal)
add_subdirectory(gemconf)
add_subdirectory(gemscape)
add_subdirectory(prg)
add_subdirectory(keyboard)
add_subdirectory(regional)
add_subdirectory(network)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME test_report COMMAND ${Python3_EXECUTABLE} -B
    ${CMAKE_CURRENT_SOURCE_DIR}/test_report.py ${CMAKE_BINARY_DIR}/report_probe)
set_tests_properties(test_report PROPERTIES LABELS unit)

add_subdirectory(security)

add_subdirectory(paths)

add_subdirectory(ted)
add_subdirectory(desktop)
