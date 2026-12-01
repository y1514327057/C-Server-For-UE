# 收集源文件
# CONFIGURE_DEPENDS：当匹配的文件发生增删时，让 CMake 在后续构建中检查是否需要重新配置。
file(GLOB_RECURSE YTS_SOURCES
    CONFIGURE_DEPENDS
    *.cpp
    *.cc
)

# 收集头文件
file(GLOB_RECURSE YTS_HEADERS
    CONFIGURE_DEPENDS
    *.hpp
)

# 创建静态库
add_library(codes STATIC
    ${YTS_SOURCES}
    ${YTS_HEADERS}
)

# 设置头文件搜索路径

# BUILD_INTERFACE：当前在项目构建目录中使用的路径。
# INSTALL_INTERFACE：项目安装后，使用者看到的路径。
target_include_directories(codes
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)


# 继承公共编译选项
target_link_libraries(codes PRIVATE  yts_options)


target_compile_options(codes PRIVATE
    $<$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>:-Werror>
)

install(TARGETS codes
    EXPORT YtsCServerTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/include")
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}" 
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp"
    )
endif()