set(INNER_TEST_NAME test_log_buffer)
# CMAKE_CURRENT_SOURCE_DIR当前正在处理的 CMakeLists.txt 所在目录
set(INNER_TEST_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/test_logger_buffer.cpp"
)

set(YTS_INNER_TEST_OUTPUT_DIRECTORY
    "${PROJECT_BINARY_DIR}/bin/inner_test"
)

add_executable(
    "${INNER_TEST_NAME}"
    "${INNER_TEST_SOURCE}"
)
# 链接依赖
target_link_libraries(
    "${INNER_TEST_NAME}"
    PRIVATE
    codes
    Threads::Threads
)
# 允许内部测试访问 codes 的内部头文件。
target_include_directories( 
    "${INNER_TEST_NAME}"
    PRIVATE
    "${PROJECT_SOURCE_DIR}/codes/src"
)

set_target_properties(
    "${INNER_TEST_NAME}"
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${YTS_INNER_TEST_OUTPUT_DIRECTORY}"
)

# 多配置生成器也使用同一个输出目录，不再追加 Debug/Release 子目录。
foreach(CONFIG IN LISTS CMAKE_CONFIGURATION_TYPES)
    string(TOUPPER "${CONFIG}" CONFIG_UPPER)
    set_target_properties("${INNER_TEST_NAME}" PROPERTIES
        "RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER}" "${YTS_INNER_TEST_OUTPUT_DIRECTORY}"
    )
endforeach()

# 将内部测试注册到 CTest，COMMAND 会解析为该目标的可执行文件路径。
add_test(NAME "${INNER_TEST_NAME}" COMMAND "${INNER_TEST_NAME}")
