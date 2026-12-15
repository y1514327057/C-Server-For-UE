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
    void Formatter::format(
        const LogRecordView &record,
        FormattedRecordBuffer &output) const noexcept
    {
        for (const auto &item : m_items)
        {
            item->format(record, output);
        }
    }
}