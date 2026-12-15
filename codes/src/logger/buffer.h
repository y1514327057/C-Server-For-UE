// include/	对外公开的头文件	使用这个库的开发者
//  src/	内部实现、内部头文件	库自身的源代码
#ifndef CODES_SRC_LOGGER_BUFFER_H
#define CODES_SRC_LOGGER_BUFFER_H

// 不用 std::stringstream，主要是为了减少动态内存分配、提高日志记录效率；自定义 Buffer 可以利用对象内部的固定缓冲区存储数据，但不代表所有数据都一定在栈上。

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>
#include <streambuf>
#include <string_view>
#include <vector>

// 这里的 INLINE_CAPACITY 是一个编译期数值参数。
template <std::size_t INLINE_CAPACITY>
class InlineBuffer
{
public:
    void append(const char *data, std::size_t size)
    {
        if (size == 0)
        {
            return;
        }
        // 意思是动态缓冲区目前没有数据。
        // 也就是说，还没有发生过溢出。
        if (m_overflow.empty() &&
            m_size + size <= INLINE_CAPACITY)
        {
            // 作用是：从一个内存地址复制指定数量的字节到另一个内存地址 std::memcpy(目标地址, 源地址, 字节数量);
            std::memcpy(
                m_inline.data() + m_size,
                data,
                size);

            m_size += size;
            return;
        }

        if (m_overflow.empty())
        {
            // 当前记录了多少字节+需要追加多少字节
            const std::size_t required_capacity = m_size + size;
            // 扩容
            m_overflow.reserve(
                std::max(INLINE_CAPACITY * 2, required_capacity));
            // insert(插入位置, 起始迭代器, 结束迭代器);
            // 插入固定缓冲区存储的数据
            // 当 vector 一开始没有元素时，begin() 和 end() 相等。
            m_overflow.insert(
                m_overflow.end(),
                m_inline.data(),
                m_inline.data() + m_size);
        }
        // insert(插入位置, 起始迭代器, 结束迭代器);
        // 插入剩余的数据
        m_overflow.insert(
            m_overflow.end(),
            data,
            data + size);

        m_size = m_overflow.size();
    }
    // 这是一种接口封装：让调用者不必自己传入指针和长度。
    void append(std::string_view value)
    {
        append(value.data(), value.size());
    }

    void append(char value)
    {
        append(&value, 1);
    }

    [[nodiscard]] const char *data() const noexcept
    {
        return m_overflow.empty() ? m_inline.data()
                                  : m_overflow.data();
    }

    [[nodiscard]] std::size_t size() const noexcept
    {
        return m_size;
    }

    [[nodiscard]] std::string_view view() const noexcept
    {
        return {data(), size()};
    }

private:
    // 固定缓冲区
    std::array<char, INLINE_CAPACITY> m_inline{};
    // 动态缓冲区
    std::vector<char> m_overflow;
    // 记录当前已经存储了多少有效字符。
    std::size_t m_size = 0;
};
// 涉及 C++ 的 I/O 流底层机制了。它的作用是：把我们前面实现的 InlineBuffer 接入 C++ 标准输出流体系，让 std::ostream 能够直接向这个自定义缓冲区写入数据
// 把标准流的写入操作转交给 buffer
template <std::size_t INLINE_CAPACITY>
class SmallStreamBuffer final : public std::streambuf
{
public:
    // explicit防止某些情况下通过隐式转换来构造 SmallStreamBuffer。
    // 构造函数
    explicit SmallStreamBuffer(
        InlineBuffer<INLINE_CAPACITY> &buffer) noexcept
        : m_buffer(buffer)
    {
    }

protected:
    // xsputn()：批量写入数据
    std::streamsize xsputn(
        const char *data,
        std::streamsize size) override
    {
        if (size <= 0)
            return 0;

        m_buffer.append(data, static_cast<std::size_t>(size));
        return size;
    }

    // int_type sputc(char character)
    // {
    //     //- pbase()：输出缓冲区起始位置。
    //     // - pptr()：当前写入位置。
    //     // - epptr()：输出缓冲区末尾之后的位置。
    //     if (pptr() < epptr())
    //     {
    //         put area *pptr()++ = character;
    //         return character
    //     }
    // }

    // int_type	类型别名，通常是 int	表示字符或 EOF
    // traits_type	字符特征类，默认是 std::char_traits<char>	定义字符相关操作规则
    // char	C++ 内置字符类型	实际存储一个字符
    // traits_type 是一套规则，int_type 是这套规则定义的类型，两者不是同一种东西。
    int_type overflow(int_type character) override
    {
        if (traits_type::eq_int_type(
                character, traits_type::eof()))
        {
            return traits_type::not_eof(character);
        }

        m_buffer.append(traits_type::to_char_type(character));

        return character;
    }

private:
    // 之前我们自定义的buffer
    InlineBuffer<INLINE_CAPACITY> &m_buffer;
};

#endif