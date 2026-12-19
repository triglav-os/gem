add_library(gemkbd STATIC keyboard.c layouts.c)

# Linked into both platform backends. Tables are constant and translator
# state belongs to the caller, so each image may carry its own copy.
set_target_properties(gemkbd PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(gemkbd
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(gemkbd PUBLIC gemtext)
target_compile_features(gemkbd PUBLIC c_std_11)

target_compile_options(gemkbd
    PRIVATE
        -Wall
        -Wextra
        -pedantic
        $<$<CONFIG:Debug>:-g>
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)
