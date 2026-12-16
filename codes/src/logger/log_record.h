#ifndef CODES_SRC_LOGGER_LOG_RECORD_VIEW_H
#define CODES_SRC_LOGGER_LOG_RECORD_VIEW_H

#include <chrono>
#include <cstdint>
// #include <source_location>
#include <string_view>

#include "logger/log_level.h"
#include "logger/log_level.h"
#include "macros.h"

namespace codes::detail
{

    struct LogRecordView
    {
        // 日志等级。
        LogLevel::Level m_level = LogLevel::Level::LOG_LV_DEBUG;

        // 日志器名称。
        std::string_view m_loggerName = "";

        // 日志正文。
        std::string_view m_message = "";

        // 日志发生的日期时间，需要创建记录时填写。
        std::chrono::system_clock::time_point m_timestamp{};

        // 从指定起点到日志发生时经过的时间，需要计算后填写。
        std::chrono::steady_clock::duration m_elapsed{};

        // 线程 ID。
        std::uint64_t m_threadId = 0;

        // 协程 ID。
        std::uint64_t m_fiberId = 0;

        // 线程名称。
        std::string_view m_threadName = "";

        // 源文件名称。
        std::string_view m_fileName = "";

        // 函数名称。
        // std::string_view m_functionName = "";

        // 源码位置，在日志调用入口获取后传入。
        // std::source_location m_location{};

        // 行号
        u32 m_line = 0;
    };

} // namespace codes::detail

#endif // CODES_SRC_LOGGER_LOG_RECORD_VIEW_H