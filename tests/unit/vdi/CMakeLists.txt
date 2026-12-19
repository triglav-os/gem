# VDI framebuffer and state regression tests.

add_executable(test_vdi
    test_vdi.c
    test_vdi_raster.c
    test_vdi_text.c
    vdi_test_support.c
    vdi_test_host.c
    vdi_reference.c
    vdi_optimized.c
    ${PROJECT_SOURCE_DIR}/src/vdi/workstation.c
    ${PROJECT_SOURCE_DIR}/src/vdi/alpha.c
    ${PROJECT_SOURCE_DIR}/src/vdi/input.c
    ${PROJECT_SOURCE_DIR}/src/vdi/misc.c
    ${PROJECT_SOURCE_DIR}/src/vdi/primitives.c
    ${PROJECT_SOURCE_DIR}/src/vdi/raster.c
    ${PROJECT_SOURCE_DIR}/src/vdi/text.c
    ${PROJECT_SOURCE_DIR}/src/vdi/vdi_core.c
    ${PROJECT_SOURCE_DIR}/src/vdi/cursor.c
    ${PROJECT_SOURCE_DIR}/src/vdi/cursor_forms.c
    ${PROJECT_SOURCE_DIR}/src/vdi/fonts.c
    ${PROJECT_SOURCE_DIR}/src/vdi/glyphs.c
    ${PROJECT_SOURCE_DIR}/src/vdi/text_utf8.c
    ${PROJECT_SOURCE_DIR}/src/vdi/unifont.c
    ${PROJECT_SOURCE_DIR}/src/vdi/surface.c
    ${PROJECT_SOURCE_DIR}/src/vdi/lines.c
    ${PROJECT_SOURCE_DIR}/src/vdi/fill.c
)

add_dependencies(test_vdi gem_runtime_fonts gem_runtime_cursors)

target_include_directories(test_vdi
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}/src/vdi
        ${PROJECT_SOURCE_DIR}/tests/unit/vdi
)

target_compile_features(test_vdi PRIVATE c_std_11)

target_compile_options(test_vdi
    PRIVATE
        -Wall
        -Wextra
        -pedantic
        $<$<CONFIG:Debug>:-g>
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)

target_compile_definitions(test_vdi
    PRIVATE
        GEM_BUILD_FONT_DIR="${GEM_RESOURCES_DIR}/fonts"
        $<$<BOOL:${GEM_UNIFONT}>:GEM_TEST_UNIFONT=1>
)

set_target_properties(test_vdi PROPERTIES
    BUILD_WITH_INSTALL_RPATH FALSE
    BUILD_RPATH "${GEM_LIBRARY_DIR}"
)

target_link_options(test_vdi
    PRIVATE
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)

target_link_libraries(test_vdi PRIVATE platform_linux gemtext m)

add_test(NAME test_vdi COMMAND test_vdi)
set_tests_properties(test_vdi PROPERTIES
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0"
)

get_property(local_tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${local_tests} PROPERTIES LABELS unit)
