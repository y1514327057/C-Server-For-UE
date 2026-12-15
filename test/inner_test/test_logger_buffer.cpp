#include <atomic>
#include <chrono>
#include <cstddef> // std::size_t
#include <cstdint> // std::uint64_t
#include <iomanip> // std::setw
#include <iostream>
#include <sstream> // std::stringstream
#include <string>
#include <string_view>

#include "logger/buffer.h"
#include "logger/buffer_config.h"
// 常量表达式（Constant Expression），用于让某些值或计算能够在编译期确定。
// 不过现代编译器也能通过常量折叠（Constant Folding）优化普通函数，因此 constexpr 并不意味着一定比普通函数快。
/*
使用场景	推荐
固定缓冲区容量	constexpr
固定协议常量	constexpr
数学常量	constexpr
简单数学工具函数	constexpr
配置文件读取结果	const
Socket 文件描述符	普通变量或 const
连接数量	普通变量
线程运行状态	std::atomic
 */
constexpr int RUNS = 7;

std::uint64_t g_target = 0;
std::atomic<std::uint64_t> BENCHMARK_SINK{0};
// 输出没有被使用，编译器可能判断其中某些操作没有必要，在优化时将它们省略。这样测到的工作量就可能与你预想的不同。
// 所以代码读取几个位置，生成一个返回值：
std::uint64_t Observe(std::string_view value) noexcept
{
    return static_cast<std::uint64_t>(value.size()) +
           static_cast<unsigned char>(value.front()) +
           static_cast<unsigned char>(value[value.size() / 2]) +
           static_cast<unsigned char>(value.back());
}
// 自定义流
std::uint64_t WriteWithSmallStreamBuffer(std::string_view message)
{
    // 自定义缓冲区
    InlineBuffer<codes::detail::LOG_MESSAGE_INLINE_CAPACITY> buffer;
    // 将流输入控制交给自定义
    SmallStreamBuffer<codes::detail::LOG_MESSAGE_INLINE_CAPACITY>
        stream_buffer(buffer);

    std::ostream stream(&stream_buffer);

    stream << message;

    return Observe(buffer.view());
}
// 默认自带的输入流
std::uint64_t WriteWithStringStream(std::string_view message)
{
    std::stringstream stream;

    stream << message;

    return Observe(stream.view());
}
// 重复执行指定操作，返回这一轮的总耗时。
template <typename T>
std::chrono::nanoseconds BenchmarkWrites(T &operation)
{
    std::uint64_t checksum = 0;
    // steady_clock 保证时间不会倒退，适合测量经过了多长时间。
    const auto begin = std::chrono::steady_clock::now();
    for (std::uint64_t iter = 0; iter < g_target; ++iter)
    {
        checksum += operation();
    }
    const auto end = std::chrono::steady_clock::now();
    // 把累计结果合并到全局变量
    // std::memory_order_relaxed 表示只要求这个操作具有原子性，不用它来保证其他内存访问的先后顺序。
    BENCHMARK_SINK.fetch_xor(checksum, std::memory_order_relaxed);

    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        end - begin);
}

// 测量 RUNS 轮，返回每轮总耗时的平均值，单位为纳秒。
template <typename Benchmark>
double Run(Benchmark &&benchmark)
{
    long double total_nanoseconds = 0.0L;

    for (int run = 0; run < RUNS; ++run)
    {
        total_nanoseconds +=
            static_cast<long double>(benchmark().count());
    }

    return static_cast<double>(total_nanoseconds / RUNS);
}

// 打印平均每轮的总耗时，以及每次操作的平均耗时。
void PrintResult(std::string_view name, double total_nanoseconds)
{
    const double nanoseconds_per_operation =
        total_nanoseconds / static_cast<double>(g_target);

    std::cout << std::left << std::setw(14) << name
              << std::right
              << total_nanoseconds << " ns total, "
              << nanoseconds_per_operation << " ns/op\n";
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        std::cerr << "Usage:./test_logger_buffer count\n";
        return 1;
    }
    g_target = std::stoull(argv[1]);
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "operations: " << g_target
              << ", average of " << RUNS << " runs\n\n";
    constexpr std::array<std::size_t, 6> MESSAGE_SIZES = {
        50, 100, 200, 500, 1000, 2048};

    for (const std::size_t message_size : MESSAGE_SIZES)
    {
        // 创建了message_size 个 'x'
        const std::string message(message_size, 'x');

        const double small_stream_buffer_nanoseconds = Run([&]()
                                                           {
            auto operation = [&]() {
                return WriteWithSmallStreamBuffer(message);
            };

            return BenchmarkWrites(operation); });

        const double stringstream_nanoseconds = Run([&]()
                                                    {
            auto operation = [&]() {
                return WriteWithStringStream(message);
            };

            return BenchmarkWrites(operation); });

        std::cout << "message: " << message_size
                  << " characters\n";

        PrintResult(
            "SmallStreamBuffer: ",
            small_stream_buffer_nanoseconds);

        PrintResult(
            "std::stringstream: ",
            stringstream_nanoseconds);

        std::cout << "speedup: "
                  << stringstream_nanoseconds /
                         small_stream_buffer_nanoseconds
                  << "x\n\n";
    }

    return 0;
}