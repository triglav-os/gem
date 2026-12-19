file(GLOB rasta_sources CONFIGURE_DEPENDS *.c)

add_library(rasta SHARED ${rasta_sources})

target_include_directories(rasta
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(rasta PUBLIC c_std_11)
target_link_libraries(rasta PUBLIC Threads::Threads PRIVATE gemkbd)

target_compile_options(rasta
    PRIVATE
        -Wall
        -Wextra
        -pedantic
)

target_compile_options(rasta
    PRIVATE
        $<$<CONFIG:Debug>:-g>
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)

target_compile_definitions(rasta PRIVATE
    GEM_INSTALL_DATA_ROOT="${CMAKE_INSTALL_FULL_DATADIR}")
