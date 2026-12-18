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

    class DateTimeFormatItem final : public Formatter::FormatItem
    {
    public:
        explicit DateTimeFormatItem(std::string_view format) : m_format(format.empty() ? DEFAULT_DATE_FORMAT : format)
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

    class FileNameFormatItem final : public Formatter::FormatItem
    {
    public:
        void format(const LogRecordView &record,
                    FormattedRecordBuffer &output) const override
        {
            output.append(record.m_fileName);
        }
    };

    class LineFormatItem final : public Formatter::FormatItem
    {
    public:
        void format(const LogRecordView &record,
                    FormattedRecordBuffer &output) const override
        {
            AppendInteger(output, record.m_line);
        }
    };

    class TabFormatItem final : public Formatter::FormatItem
    {
    public:
        void format(const LogRecordView &,
                    FormattedRecordBuffer &output) const override
        {
            output.append('\t');
        }
    };

    class FiberIdFormatItem final : public Formatter::FormatItem
    {
    public:
        void format(const LogRecordView &record,
                    FormattedRecordBuffer &output) const override
        {
            AppendInteger(output, record.m_fiberId);
        }
    };

    class ThreadNameFormatItem final : public Formatter::FormatItem
    {
    public:
        void format(const LogRecordView &record,
                    FormattedRecordBuffer &output) const override
        {
            output.append(record.m_threadName);
        }
    };

    // 其中 (*) 表示函数指针。FormatItemFactory 是类型名。
    using FormatItemFactory =
        std::unique_ptr<Formatter::FormatItem> (*)(std::string_view);

    // 创建两个模板
    // 创建不需要额外配置的格式化项。
    template <typename Item>
    [[nodiscard]]
    std::unique_ptr<Formatter::FormatItem>
    CreateSimpleFormatItem(std::string_view)
    {
        return std::make_unique<Item>();
    }

    // 创建需要格式字符串配置的格式化项。
    template <typename Item>
    [[nodiscard]]
    std::unique_ptr<Formatter::FormatItem>
    CreateConfiguredFormatItem(std::string_view format)
    {
        return std::make_unique<Item>(format);
    }

    // 示例格式：
    // "%d%T%t%T%F%T%N%T[%p]%T%f:%l%T%m%n"

    [[nodiscard]]
    const std::unordered_map<char, FormatItemFactory> &GetFormatItemFactories()
    {
        static const std::unordered_map<char, FormatItemFactory>
            FORMAT_ITEM_FACTORIES{
                {'m', &CreateSimpleFormatItem<MessageFormatItem>},      // 日志正文
                {'p', &CreateSimpleFormatItem<LevelFormatItem>},        // 日志等级
                {'r', &CreateSimpleFormatItem<ElapsedFormatItem>},      // 经过的毫秒数
                {'c', &CreateSimpleFormatItem<LoggerNameFormatItem>},   // 日志器名称
                {'t', &CreateSimpleFormatItem<ThreadIdFormatItem>},     // 线程 ID
                {'n', &CreateSimpleFormatItem<NewLineFormatItem>},      // 换行
                {'d', &CreateConfiguredFormatItem<DateTimeFormatItem>}, // 日期时间
                {'u', &CreateSimpleFormatItem<MicrosecondsFormatItem>}, // 秒内微秒数
                {'f', &CreateSimpleFormatItem<FileNameFormatItem>},     // 文件名
                {'l', &CreateSimpleFormatItem<LineFormatItem>},         // 行号
                {'T', &CreateSimpleFormatItem<TabFormatItem>},          // 制表符
                {'F', &CreateSimpleFormatItem<FiberIdFormatItem>},      // 协程 ID
                {'N', &CreateSimpleFormatItem<ThreadNameFormatItem>}    // 线程名称
        };

        return FORMAT_ITEM_FACTORIES;
    }

    [[nodiscard]]
    std::unique_ptr<Formatter::FormatItem>
    CreateFormatItem(char directive, std::string_view format)
    {
        const auto &factories = GetFormatItemFactories();

        const auto it = factories.find(directive);

        ASSERT_RETVAL2(
            it != factories.end(),
            nullptr,
            "unknown logger format directive: " << directive);

        return it->second(format);
    }

    // 示例格式：
    // %d{%Y-%m-%d %H:%M:%S}.%u%Tthread=%t%Tfiber=%F%T[%p]%T%f:%l%T%m%n

    void Formatter::addLiteral(std::string &literal)
    {
        if (literal.empty())
        {
            return;
        }

        m_items.push_back(
            std::make_unique<LiteralFormatItem>(std::move(literal)));
        // 为什么已经 std::move 了，还要 clear()？
        // 因为 C++ 只保证被移动后的 std::string 仍然有效，但其具体内容处于有效但未指定的状态。
        //     不能依赖它一定变成空字符串。
        literal.clear();
    }

    // 示例：
    // %d{%Y-%m-%d %H:%M:%S}.%u%Tthread=%t%Tfiber=%F%T[%p]%T%f:%l%T%m%n

    int Formatter::parse()
    {
        std::string literal;

        for (std::size_t index = 0; index < m_pattern.size(); ++index)
        {
            // 普通字符先累计起来。
            if (m_pattern[index] != '%')
            {
                literal.push_back(m_pattern[index]);
                continue;
            }

            // '%' 后面必须还有一个字符。
            // 防止尾部 name=%
            ASSERT_RETVAL2(
                index + 1 < m_pattern.size(),
                -1,
                "logger format pattern ends with an incomplete directive");

            const char directive = m_pattern[++index];

            // "%%" 表示普通字符 '%'。
            if (directive == '%')
            {
                literal.push_back('%');
                continue;
            }

            // 遇到格式标记，先保存之前累计的普通文本。
            addLiteral(literal);

            std::string_view item_format;

            // 解析可选的 "{配置内容}"。
            if (index + 1 < m_pattern.size() &&
                m_pattern[index + 1] == '{')
            {
                // 字符串.find(要找的字符, 从哪个下标开始找);
                const std::size_t closing_brace =
                    m_pattern.find('}', index + 2);

                ASSERT_RETVAL2(
                    closing_brace != std::string::npos &&
                        closing_brace != index + 2,
                    -2,
                    "missing a closing brace or empty format");
                // substr(开始下标, 提取多少个字符);
                // 它不会重新创建或复制这 8 个字符，而是记录这段字符的起始地址和长度。
                item_format = std::string_view(m_pattern).substr(
                    index + 2,
                    closing_brace - index - 2);

                index = closing_brace;
            }

            // 单独的 "%d" 使用默认日期格式。
            if (directive == 'd' && item_format.empty())
            {
                item_format = DEFAULT_DATE_FORMAT;
            }

            auto item = CreateFormatItem(directive, item_format);

            ASSERT_RETVAL2(
                item != nullptr,
                -3,
                "failed to create format item: " << directive);

            m_items.push_back(std::move(item));
        }

        // 保存格式字符串末尾剩下的普通文本。
        addLiteral(literal);

        return 0;
    }
} // namespace codes::detail