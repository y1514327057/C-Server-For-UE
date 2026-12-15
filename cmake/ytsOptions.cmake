# 这里创建了一个名为 yts_options 的接口库。
add_library(yts_options INTERFACE)

# 	开启更多编译警告
target_compile_options(yts_options INTERFACE
    $<$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>:
        -Wall
        -Wextra
        -Wpedantic
        -fno-strict-aliasing
    >
)

# Linux 平台使用 PIC 它常用于生成共享库（Shared Library），使代码可以加载到不同的内存地址。
target_compile_options(yts_options INTERFACE
    $<$<AND:$<PLATFORM_ID:Linux>,$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>>:
        -fPIC
    >
)

# 当构建配置为 Debug 时，CMake 会给编译器添加： -DYTS_DEBUG
target_compile_definitions(yts_options INTERFACE
    $<$<CONFIG:Debug>:YTS_DEBUG>
)

# Debug 编译参数  -O0	关闭优化
# -g3	生成较完整的调试信息，包括宏信息
# -ggdb	生成适合 GDB 使用的调试信息
target_compile_options(yts_options INTERFACE
    $<$<CONFIG:Debug>:-O0>
    $<$<CONFIG:Debug>:-g3>
    $<$<CONFIG:Debug>:-ggdb>
)
# 其他模式
target_compile_options(yts_options INTERFACE
    $<$<CONFIG:Release>:-O2>
    $<$<CONFIG:Release>:-fno-omit-frame-pointer>

    $<$<CONFIG:RelWithDebInfo>:-O2>
    $<$<CONFIG:RelWithDebInfo>:-g>
    $<$<CONFIG:RelWithDebInfo>:-fno-omit-frame-pointer>
)
# 这意味着 Release 和 RelWithDebInfo 模式会定义：
# define NDEBUG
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

