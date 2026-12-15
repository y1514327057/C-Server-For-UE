#ifndef CODES_SRC_LOGGER_BUFFER_CONFIG_H
#define CODES_SRC_LOGGER_BUFFER_CONFIG_H
#include <cstddef>

namespace codes::detail
{
    // std::size_t 是一个无符号整数类型，通常用于表示：
    // - 数组长度
    // - 容器大小
    // - 内存大小
    // - 对象占用空间
    // inline constexpr 是为了让这个常量可以直接定义在头文件中，被多个 .cpp 文件包含，同时不会产生重复定义问题。
    
    //正文日志
    inline constexpr std::size_t LOG_MESSAGE_INLINE_CAPACITY = 128;
    //Print正文日志
    inline constexpr std::size_t PRINTF_FORMAT_INLINE_CAPACITY = 128;
    //包含完整信息的日志
    inline constexpr std::size_t FORMATTED_RECORD_INLINE_CAPACITY = 256;

    
}

#endif