#include "logger/formatter.h"
#include <unordered_map>

namespace codes::detail
{
    constexpr std::string_view DEFAULT_DATE_FORMAT = "%Y-%m-%d %H:%M%S";

    Formatter::Formatter(std::string_view pattern) : m_pattern(pattern)
    {
        if (parse())
        {
            throw std::invalid_argument("invalid log formatter");
        }
    }

    void Formatter::format(const LogRecordView &record,
                           FormattedRecordBuffer &output) const
    {
        for (const auto &item : m_items)
        {
            item->format(record, output);
        }
    }

    template <typename T>
    void AppendInteger(FormattedRecordBuffer &output, T value)
    {
        std::array<char, 24> buffer{};

        const auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value);

        ASSERT_RETNONE2(result.ec == std::errc{}, "trans " << value << " to chars failed.");

        output.append(buffer.data(), static_cast<std::size_t>(result.ptr - buffer.data()));
    }

    class LiteralFormatItem final : public Formatter::FormatItem
    {
    public:
        explicit LiteralFormatItem(std::string value)
            : m_value(std::move(value))
        {
        }

        void format(const LogRecordView &,
                    FormattedRecordBuffer &output) const override
        {
            output.append(m_value);
        }

    private:
        std::string m_value;
    };

    class MessageFormatItem final : public Formatter::FormatItem
    {
    public:
        void format(const LogRecordView &record,
                    FormattedRecordBuffer &output) const override
        {
            output.append(record.m_message);
        }
    };

    class LevelFormatItem final : public Formatter::FormatItem
    {
    public:
        void format(const LogRecordView &record,
                    FormattedRecordBuffer &output) const override
        {
            output.append(LogLevel::ToString(record.m_level));
        }
    };

    class ElapsedFormatItem final : public Formatter::FormatItem
    {
    public:
        void format(const LogRecordView &record,
                    FormattedRecordBuffer &output) const override
        {
            const auto milliseconds =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    record.m_elapsed);

            AppendInteger(output, milliseconds.count());
        }
    };

    class LoggerNameFormatItem final : public Formatter::FormatItem
    {
    public:
        void format(const LogRecordView &record,
                    FormattedRecordBuffer &output) const override
        {
            output.append(record.m_loggerName);
        }
    };

    class ThreadIdFormatItem final : public Formatter::FormatItem
    {
    public:
        void format(const LogRecordView &record,
                    FormattedRecordBuffer &output) const override
        {
            AppendInteger(output, record.m_threadId);
        }
    };

    class NewLineFormatItem final : public Formatter::FormatItem
    {
    public:
        void format(const LogRecordView &,
                    FormattedRecordBuffer &output) const override
        {
            output.append('\n');
        }
    };

    class DateTimeFormate final : public Formatter::FormatItem
    {
        explicit DateTimeFormate(std::string_view format) : m_format(format.empty() ? DEFAULT_DATE_FORMAT : format)
        {
        }

        void format(const LogRecordView &record,
                    FormattedRecordBuffer &output) const override
        {
            static thread_local std::time_t last_second = 0;
            static thread_local char cached_date_time[20]{'\0'};

            const auto duration = record.m_timestamp.time_since_epoch();

            const auto current_second = static_cast<std::time_t>(
                std::chrono::duration_cast<std::chrono::seconds>(
                    duration)
                    .count());

            if (current_second != last_second)
            {
                std::tm buffer{};

#if defined(_WIN32)
                const errno_t result = (&buffer, &current_second);

                ASSERT_RETNONE2(
                    result == 0,
                    "failed to convert log time to local time");
#else
                const std::tm *result =
                    localtime_r(&current_second, &buffer);

                ASSERT_RETNONE2(
                    result != nullptr,
                    "failed to convert log time to local time");
#endif

                const std::size_t size = std::strftime(
                    cached_date_time,
                    sizeof(cached_date_time),
                    m_format.c_str(),
                    &buffer);

                ASSERT_RETNONE2(
                    size != 0,
                    "failed to format log time");

                last_second = current_second;
            }

            output.append(cached_date_time);
        }

    private:
        std::string m_format;
    };

    class MicrosecondsFormatItem final : public Formatter::FormatItem
    {
    public:
        void format(const LogRecordView &record,
                    FormattedRecordBuffer &output) const override
        {
            // 转换成微秒
            const auto total_microseconds =
                std::chrono::duration_cast<std::chrono::microseconds>(
                    record.m_timestamp.time_since_epoch())
                    .count();
            // 取余 拿到微秒部分
            auto microseconds = total_microseconds % 1000000;

            if (microseconds < 0)
            {
                microseconds += 1000000;
            }
            // 防止堆上分配
            std::array<char, MICROSECONDS_WIDTH> digits{};

            auto remaining = static_cast<std::uint32_t>(microseconds);

            for (std::size_t index = digits.size(); index > 0; --index)
            {
                // 存储 微秒字符
                digits[index - 1] =
                    static_cast<char>('0' + remaining % 10);

                remaining /= 10;
            }

            output.append(digits.data(), digits.size());
        }

    private:
        // 六个字节并不是用来存储微秒整数，而是用来存储微秒对应的六个字符
        static constexpr std::size_t MICROSECONDS_WIDTH = 6;
    };
} // namespace codes::detail