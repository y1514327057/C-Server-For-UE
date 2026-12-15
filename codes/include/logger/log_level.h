#ifndef CODES_INCLUDE_LOGGER_LOG_LEVEL_H
#define CODES_INCLUDE_LOGGER_LOG_LEVEL_H

#include <cstdint>
#include <string_view>

#include <export.h>

namespace codes
{
    class YTS_API LogLevel final
    {
    public:
        enum class Level : std::uint8_t
        {
            LOG_LV_DEBUG = 1, // 调试信息
            LOG_LV_INFO = 2,  // 正常运行信息
            LOG_LV_WARN = 3,  // 警告信息
            LOG_LV_ERROR = 4, // 错误信息
            LOG_LV_FATAL = 5, // 严重故障
            LOG_LV_OFF = 6    // 关闭日志
        };
        // std::string_view name = "DEBUG";通常不需要动态分配内存，适合这里这种返回固定日志名称的场景。
        [[nodiscard]]
        static std::string_view ToString(Level level) noexcept;
        // 因为日志系统通常允许用户通过配置文件设置日志等级。
        [[nodiscard]]
        static Level FromString(std::string_view value) noexcept;
    };
}

#endif