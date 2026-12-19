file(GLOB platform_linux_sources CONFIGURE_DEPENDS *.c)

add_library(platform_linux SHARED ${platform_linux_sources})

target_include_directories(platform_linux
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(platform_linux PUBLIC c_std_11)
target_link_libraries(platform_linux PUBLIC Threads::Threads PRIVATE gemkbd)

target_compile_options(platform_linux
    PRIVATE
        -Wall
        -Wextra
        -pedantic
)

target_compile_options(platform_linux
    PRIVATE
        $<$<CONFIG:Debug>:-g>
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)

target_compile_definitions(platform_linux PRIVATE
    GEM_INSTALL_DATA_ROOT="${CMAKE_INSTALL_FULL_DATADIR}")
