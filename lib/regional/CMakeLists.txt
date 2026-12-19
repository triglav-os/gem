add_library(gemregional STATIC regional.c regional_format.c)

set_target_properties(gemregional PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(gemregional
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

# gemconf resolves XDG paths through the platform HAL, which the consumer
# links (libgem, AES or a platform backend).
target_link_libraries(gemregional PUBLIC gemconf)
target_compile_features(gemregional PUBLIC c_std_11)

target_compile_options(gemregional
    PRIVATE
        -Wall
        -Wextra
        -pedantic
        $<$<CONFIG:Debug>:-g>
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)
