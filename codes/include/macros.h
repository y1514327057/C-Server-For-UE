#ifndef YTS_INCLUDE_YTS_MACROS_H
#define YTS_INCLUDE_YTS_MACROS_H

// 代码
#include <cassert>
#include <iostream>
#include <cstdint>


// 宏1：基础断言
#define YTS_ASSERT(x) \
    if (!(x)) [[unlikely]] \
    { \
        std::cerr << __FILE__ << ":" << __LINE__ \
                  << " ASSERT FAILED: " << #x \
                  << "\nStacktrace: to do\n"; \
        assert(x); \
    }


// 宏2：带额外信息的断言
#define YTS_ASSERT2(x, w) \
    if (!(x)) [[unlikely]] \
    { \
        std::cerr << "Assert " << #x << " failed.[" << w << "].\n"; \
        assert(x); \
    }


// 防止悬空 do while(0)

//有返回值

#define ASSERT_RETVAL(x, val) \
do { \
    if (x) [[likely]] break; \
    YTS_ASSERT(x); \
    return val; \
} while (0)


#define ASSERT_RETVAL2(x, val, info) \
do { \
    if (x) [[likely]] break; \
    YTS_ASSERT2(x, info); \
    return val; \
} while (0)


// 无返回值

#define ASSERT_RETNONE(x) \
do { \
    if (x) [[likely]] break; \
    YTS_ASSERT(x); \
    return; \
} while (0)


#define ASSERT_RETNONE2(x, info) \
do { \
    if (x) [[likely]] break; \
    YTS_ASSERT2(x, info); \
    return; \
} while (0) 

// 无影响
#define ASSERT_NOEFFECT(x) \
do { \
    if (x) [[likely]] break; \
    YTS_ASSERT(x); \
} while (0)

#define ASSERT_NOEFFECT2(x, info) \
do { \
    if (x) [[likely]] break; \
    YTS_ASSERT2(x, info); \
} while (0)


// 跳过
#define ASSERT_CONTINUE(x) \
if (!(x)) [[unlikely]] { \
    YTS_ASSERT(x); \
    continue; \
} else {}

#define ASSERT_CONTINUE2(x, info) \
if (!(x)) [[unlikely]] { \
    YTS_ASSERT2(x, info); \
    continue; \
} else {}

// 跳出循环
#define ASSERT_BREAK(x) \
if (!(x)) [[unlikely]] { \
    YTS_ASSERT(x); \
    break; \
} else {}

#define ASSERT_BREAK2(x, info) \
if (!(x)) [[unlikely]] { \
    YTS_ASSERT2(x, info); \
    break; \
} else {}

// 使用 constexpr 代替 #define 定义数值常量。

// 因为 constexpr 具有类型检查能力，调试时也更容易定位问题。
using u8 = uint8_t;
using s8 = int8_t;

using u16 = uint16_t;
using s16 = int16_t;

using u32 = uint32_t;
using s32 = int32_t;

using u64 = uint64_t;
using s64 = int64_t;
// Maximum values
constexpr u8 MAX_U8 = 0xFF;
constexpr u16 MAX_U16 = 0xFFFF;
constexpr u32 MAX_U32 = 0xFFFFFFFF;
constexpr u64 MAX_U64 = ~0ULL;

// Invalid values
constexpr u8 INVALID8 = MAX_U8;
constexpr u16 INVALID16 = MAX_U16;
constexpr u32 INVALID32 = MAX_U32;
constexpr u64 INVALID64 = MAX_U64;




#endif