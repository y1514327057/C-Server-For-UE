file(GLOB YTS_TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cxx"
)

list(SORT YTS_TEST_SOURCES)

find_package(Threads REQUIRED)

set(YTS_TEST_OUTPUT_DIRECTORY
    "${PROJECT_SOURCE_DIR}/bin/tests"
)


foreach(TEST_SOURCE IN LISTS YTS_TEST_SOURCES)
    message(STATUS "==============${TEST_SOURCE}")
    # 获取文件名
    get_filename_component(TEST_NAME "${TEST_SOURCE}" NAME_WE)

    message(STATUS ">>>>>>>>>>>>>>>${TEST_NAME}")
    # TARGET 是 CMake 的条件判断关键字，用来检查指定的构建目标是否已经存在。
    if(TARGET "${TEST_NAME}")
        message(FATAL_ERROR
            "Cannot create test target '${TEST_NAME}': a target with that name already exists"
        )
    endif()
    # 添加可执行程序
    add_executable("${TEST_NAME}" "${TEST_SOURCE}")

    # 通过 codes 的 PUBLIC 配置继承公共头文件路径，并链接线程依赖。
    target_link_libraries("${TEST_NAME}" PRIVATE codes Threads::Threads)

    set_target_properties("${TEST_NAME}" PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${YTS_TEST_OUTPUT_DIRECTORY}"
    )

    # 多配置生成器默认会追加 Debug/Release 子目录，这里保持输出路径一致。
    # 就是遍历当前生成器支持的所有配置
    foreach(CONFIG IN LISTS CMAKE_CONFIGURATION_TYPES)

        string(TOUPPER "${CONFIG}" CONFIG_UPPER)

        set_target_properties("${TEST_NAME}" PROPERTIES
            "RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER}" "${YTS_TEST_OUTPUT_DIRECTORY}"
        )

    endforeach()
    # 注册执行该程序
    add_test(NAME "${TEST_NAME}" COMMAND "${TEST_NAME}")

endforeach()


add_subdirectory(inner_test)
