cmake_minimum_required(VERSION 3.25)

# 指定 C/C++ 编译器  确定编译器版本
set(CMAKE_C_COMPILER "/usr/bin/gcc"
    CACHE FILEPATH "C Compiler" FORCE)

set(CMAKE_CXX_COMPILER "/usr/bin/g++"
    CACHE FILEPATH "C++ Compiler" FORCE)
# 编辑器直接读取 CMake 生成的编译参数，而不是手动维护配置。
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# C++ 标准
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# 项目信息
project(YtsCServer
    VERSION 1.0
    LANGUAGES CXX
)

# CMake 内置模块
# 生成跨平台安装目录变量
include(GNUInstallDirs)
# 提供生成 CMake 包配置文件
include(CMakePackageConfigHelpers)

# 构建选项
option(YtsCServer_BUILD_EXAMPLES "Build examples" ON)
option(YtsCServer_BUILD_TESTS "Build tests" ON)
option(YtsCServer_BUILD_TOOLS "Build tools" ON)

# 默认构建类型
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Choose the type of build." FORCE)
endif()

set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
    Debug
    Release
    RelWithDebInfo
    MinSizeRel
)

message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")

# 获取 CPU 逻辑核心数
cmake_host_system_information(
    RESULT CPU_NUMS
    QUERY NUMBER_OF_LOGICAL_CORES
)

message(STATUS "CPU logical cores: ${CPU_NUMS}")

# 计算并行编译任务数
math(EXPR JOBS "${CPU_NUMS}+${CPU_NUMS}/2")

set(CMAKE_BUILD_PARALLEL_LEVEL ${JOBS}
    CACHE STRING "Number of parallel build jobs"
)

message(STATUS "Compiler default work jobs: ${CMAKE_BUILD_PARALLEL_LEVEL}")


# 包含继承配置
include(cmake/ytsOptions.cmake)
install(TARGETS yts_options EXPORT YtsCServerTargets)
# 添加子文件夹配置
add_subdirectory(codes)

if(YtsCServer_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()

if(YtsCServer_BUILD_TOOLS)
    add_subdirectory(tools)
endif()



# 导出 CMake Targets 配置
# 生成可被外部 find_package 引入的 targets 导出脚本，并为导出的目标加上 YtsCServer:: 命名空间前缀
install(EXPORT YtsCServerTargets
    FILE YtsCServerTargets.cmake
    NAMESPACE YtsCServer::
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/YtsCServer"
)