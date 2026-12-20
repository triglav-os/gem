# Regional settings: a GEM window and the gem-regional shell command.
add_executable(regional regional_app.c zone_picker.c)
target_link_libraries(regional PRIVATE gem gemctl gemregional)
set_target_properties(regional PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${GEM_APPS_DIR})
target_compile_options(regional PRIVATE -Wall -Wextra -pedantic
    $<$<CONFIG:Debug>:-g;-fsanitize=address,undefined>)
target_link_options(regional PRIVATE
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>)

add_executable(gem_regional_cli cli.c)
target_link_libraries(gem_regional_cli PRIVATE gemregional gemconf platform_linux)
set_target_properties(gem_regional_cli PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${GEM_TOOLS_DIR}
    OUTPUT_NAME gem-regional)
target_include_directories(gem_regional_cli PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_compile_options(gem_regional_cli PRIVATE -Wall -Wextra -pedantic
    $<$<CONFIG:Debug>:-g;-fsanitize=address,undefined>)
target_link_options(gem_regional_cli PRIVATE
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
