#include <logger/log_level.h>
#include <algorithm>
#include <array>
#include <cctype>
#include <string>

namespace codes
{

    std::string_view LogLevel::ToString(Level level) noexcept
    {
        switch (level)
        {
#define XX(name)               \
    case Level::LOG_LV_##name: \
        return #name;

            XX(DEBUG)
            XX(INFO)
            XX(WARN)
            XX(ERROR)
            XX(FATAL)
            XX(OFF)
#undef XX
        default:
            return "UNKNOWN";
        }
    }

    LogLevel::Level LogLevel::FromString(std::string_view value) noexcept
    {   
        //定义一个长度为 6 的字符数组。
        std::array<char, 6> normalized{};
        //遍历一个范围，对每个元素执行指定操作，并将结果写入另一个范围。
        std::transform(
            value.begin(),
            value.end(),
            normalized.begin(),
            [](unsigned char character)
            {
                return static_cast<char>(std::toupper(character));
            });

        const std::string_view upper_value(normalized.data(), value.size());

#define XX(name)              \
    if (upper_value == #name) \
        return Level::LOG_LV_##name;

        XX(DEBUG)
        XX(INFO)
        XX(WARN)
        XX(ERROR)
        XX(FATAL)
        XX(OFF)

#undef XX
        return Level::LOG_LV_OFF;
    }

}