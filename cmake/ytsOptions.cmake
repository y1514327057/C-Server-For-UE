add_library(yts_options INTERFACE)

target_compile_options(yts_options INTERFACE
    $<$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>:
        -Wall
        -Wextra
        -Wpedantic
        -fno-strict-aliasing
    >
)


target_compile_options(yts_options INTERFACE
    $<$<AND:$<PLATFORM_ID:Linux>,$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>>:
        -fPIC
    >
)
target_compile_definitions(yts_options INTERFACE
    $<$<CONFIG:Debug>:YTS_DEBUG>
)

target_compile_options(yts_options INTERFACE
    $<$<CONFIG:Debug>:-O0>
    $<$<CONFIG:Debug>:-g3>
    $<$<CONFIG:Debug>:-ggdb>
)

target_compile_options(yts_options INTERFACE
    $<$<CONFIG:Release>:-O2>
    $<$<CONFIG:Release>:-fno-omit-frame-pointer>

    $<$<CONFIG:RelWithDebInfo>:-O2>
    $<$<CONFIG:RelWithDebInfo>:-g>
    $<$<CONFIG:RelWithDebInfo>:-fno-omit-frame-pointer>
)

target_compile_definitions(yts_options INTERFACE
    $<$<CONFIG:Release>:NDEBUG>
    $<$<CONFIG:RelWithDebInfo>:NDEBUG>
)

option(ENABLE_COVERAGE
    "Enable code coverage instrumentation"
    OFF
)

if(ENABLE_COVERAGE)
    target_compile_options(yts_options INTERFACE
        $<$<CONFIG:Debug>:--coverage>
    )

    target_link_options(yts_options INTERFACE
        $<$<CONFIG:Debug>:--coverage>
    )
endif()

