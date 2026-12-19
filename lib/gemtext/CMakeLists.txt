add_library(gemtext STATIC charset.c)

# Linked into shared VDI/AES/client libraries and applications alike. The
# helpers are stateless, so duplicate copies in several images are harmless.
set_target_properties(gemtext PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(gemtext
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(gemtext PUBLIC c_std_11)

target_compile_options(gemtext
    PRIVATE
        -Wall
        -Wextra
        -pedantic
        $<$<CONFIG:Debug>:-g>
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)
