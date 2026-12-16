#ifndef CODES_SRC_LOGGER_FORMATTER_H
#define CODES_SRC_LOGGER_FORMATTER_H

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "logger/buffer.h"
#include "logger/buffer_config.h"
#include "logger/log_record.h"

namespace codes::detail
{

    // 保存格式化后的完整日志记录。
    // 别名
    using FormattedRecordBuffer = InlineBuffer<FORMATTED_RECORD_INLINE_CAPACITY>;

    // 禁止继承
    class Formatter final
    {
    public:
        // 所有格式化项的抽象基类。
        class FormatItem
        {
        public:
            virtual ~FormatItem() = default;
            //
            //凡是涉及到内存分配，即使有极小概率也不能保证不抛异常
            //
            virtual void format(const LogRecordView &record,
                                FormattedRecordBuffer &output) const= 0;
        };

        // explicit 用来限制构造函数参与隐式转换。
        explicit Formatter(std::string_view pattern);

        void format(const LogRecordView &record, FormattedRecordBuffer &output) const;

        [[nodiscard]]
        const std::string &getPattern() const noexcept
        {
            return m_pattern;
        }

    private:
        int parse();
        void addLiteral(std::string &literal);

    private:
        std::string m_pattern = "";

        std::vector<std::unique_ptr<FormatItem>> m_items;
    };

} // namespace codes::detail

#endif