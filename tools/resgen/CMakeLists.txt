add_executable(resgen resgen.c png_form.c rsc_writer.c unifont.c)

set_target_properties(resgen PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}
)

target_include_directories(resgen
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(resgen PRIVATE c_std_11)

target_compile_options(resgen
    PRIVATE
        -Wall
        -Wextra
        -pedantic
)

target_compile_options(resgen
    PRIVATE
        $<$<CONFIG:Debug>:-g>
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)

target_link_options(resgen
    PRIVATE
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)

add_custom_command(OUTPUT ${GEM_RESOURCES_DIR}/cursors.rsc
    COMMAND ${CMAKE_COMMAND} -E env
        ASAN_OPTIONS=detect_leaks=0
        LSAN_OPTIONS=detect_leaks=0
        $<TARGET_FILE:resgen> cursors
        -t 01234567
        -o ${GEM_RESOURCES_DIR}/cursors.rsc
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/POINTER.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/IBEAM.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/BEE.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/POINTHAND.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/FLATHAND.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/THINCROSS.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/THICKCROSS.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/OUTLINECROSS.PNG
    DEPENDS
        resgen
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/POINTER.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/IBEAM.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/BEE.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/POINTHAND.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/FLATHAND.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/THINCROSS.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/THICKCROSS.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/cursors/OUTLINECROSS.PNG
    COMMENT "Generating GEM runtime cursor resource"
    VERBATIM)
add_custom_target(gem_runtime_cursors ALL DEPENDS ${GEM_RESOURCES_DIR}/cursors.rsc)

add_custom_command(OUTPUT ${GEM_RESOURCES_DIR}/alert_icons.rsc
    COMMAND ${CMAKE_COMMAND} -E env
        ASAN_OPTIONS=detect_leaks=0
        LSAN_OPTIONS=detect_leaks=0
        $<TARGET_FILE:resgen> icons
        -o ${GEM_RESOURCES_DIR}/alert_icons.rsc
        ${PROJECT_SOURCE_DIR}/docs/images/originals/icons/EXCLAMATION.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/icons/QUESTION.PNG
        ${PROJECT_SOURCE_DIR}/docs/images/originals/icons/STOP.PNG
    DEPENDS resgen ${PROJECT_SOURCE_DIR}/docs/images/originals/icons/EXCLAMATION.PNG ${PROJECT_SOURCE_DIR}/docs/images/originals/icons/QUESTION.PNG ${PROJECT_SOURCE_DIR}/docs/images/originals/icons/STOP.PNG
    COMMENT "Generating GEM alert icon resource"
    VERBATIM)
add_custom_target(gem_runtime_alert_icons ALL DEPENDS ${GEM_RESOURCES_DIR}/alert_icons.rsc)

# GNU Unifont is a separate fallback for characters the Atari ST fonts lack.
# The pinned release is downloaded once into build/deps and verified.
option(GEM_UNIFONT "Download GNU Unifont and build the VDI glyph fallback" ON)
if(GEM_UNIFONT)
    set(gem_unifont_version 17.0.03)
    set(gem_unifont_sha256
        a331625847ecbb88e1d0e54dcb4871f53ff85c1046b6706b758f3bf6cc4ac7cf)
    set(gem_unifont_archive
        ${CMAKE_BINARY_DIR}/deps/downloads/unifont-${gem_unifont_version}.hex.gz)
    set(gem_unifont_hex
        ${CMAKE_BINARY_DIR}/deps/unifont/unifont-${gem_unifont_version}.hex)
    add_custom_command(OUTPUT ${gem_unifont_hex}
        COMMAND ${CMAKE_COMMAND}
            -DURL=https://unifoundry.com/pub/unifont/unifont-${gem_unifont_version}/font-builds/unifont-${gem_unifont_version}.hex.gz
            -DARCHIVE=${gem_unifont_archive}
            -DSHA256=${gem_unifont_sha256}
            -DOUTPUT=${gem_unifont_hex}
            -P ${PROJECT_SOURCE_DIR}/tools/scripts/unifont.cmake
        DEPENDS ${PROJECT_SOURCE_DIR}/tools/scripts/unifont.cmake
        COMMENT "Fetching GNU Unifont ${gem_unifont_version}"
        VERBATIM)
    add_custom_command(OUTPUT ${GEM_RESOURCES_DIR}/fonts/unifont.ugf
        COMMAND ${CMAKE_COMMAND} -E make_directory ${GEM_RESOURCES_DIR}/fonts
        COMMAND ${CMAKE_COMMAND} -E env
            ASAN_OPTIONS=detect_leaks=0
            LSAN_OPTIONS=detect_leaks=0
            $<TARGET_FILE:resgen> unifont
            -o ${GEM_RESOURCES_DIR}/fonts/unifont.ugf ${gem_unifont_hex}
        DEPENDS resgen ${gem_unifont_hex}
        COMMENT "Generating the Unifont glyph fallback"
        VERBATIM)
    add_custom_target(gem_runtime_unifont ALL
        DEPENDS ${GEM_RESOURCES_DIR}/fonts/unifont.ugf)
    add_dependencies(gem_runtime_fonts gem_runtime_unifont)
endif()
