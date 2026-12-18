#include <iostream>
#include <chrono>
#include <ctime>
#include <string>

void test_time(int times)
{
    const std::string &format = "%Y-%m-%d %H:%M:%S";

    static thread_local time_t last_second = 0;
    static thread_local char cached_date_time[20] = {'\0'};

    auto t1 = std::chrono::steady_clock::now();

    for (int i = 0; i < times; ++i)
    {
    }

    auto t2 = std::chrono::steady_clock::now();

    // 每次都转换时间并生成日期文本。
    for (int i = 0; i < times; ++i)
    {
        struct tm tm;
        // 它获取当前日历时间，通常以 Unix 时间戳表示，即从 1970 年 1 月 1 日 00:00:00 UTC 到现在经过的秒数。
        time_t now = time(0);

        localtime_r(&now, &tm);

        char buf[64];
        strftime(buf, sizeof(buf), format.c_str(), &tm);
    }

    auto t3 = std::chrono::steady_clock::now();

    // 同一秒内复用日期文本。
    for (int i = 0; i < times; ++i)
    {
        auto now = std::chrono::system_clock::now();
        auto duration = now.time_since_epoch();

        time_t current_second =
            std::chrono::duration_cast<std::chrono::seconds>(
                duration)
                .count();

        /*
         * 原注释：
         * localtime_r 和 strftime 的性能消耗
         * 是 chrono::system_clock 的 10～15 倍。
         *
         * 简单的优化是，当秒数发生变化时再执行转换，
         * 秒数没变时使用上一次的字符串。
         */
        if (current_second != last_second)
        {
            struct tm buf;

            localtime_r(&current_second, &buf);

            strftime(
                cached_date_time,
                sizeof(cached_date_time),
                "%Y-%m-%d %H:%M:%S",
                &buf);

            last_second = current_second;
        }
    }

    auto t4 = std::chrono::steady_clock::now();

    auto base = t2 - t1;
    auto diff1 = t3 - t2 - base;
    auto diff2 = t4 - t3 - base;

    auto base_ns =
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            base)
            .count();

    auto diff1_ns =
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            diff1)
            .count();

    auto diff2_ns =
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            diff2)
            .count();

    std::cout << "基础耗时: " << base_ns << " ns\n";
    std::cout << "原耗时: " << diff1_ns << " ns\n";
    std::cout << "现耗时: " << diff2_ns << " ns\n";

    std::cout << "优化倍数: "
              << static_cast<double>(diff1_ns) / diff2_ns
              << '\n';
}

int main(int argc, char **argv)
{
    int times = 0;

    if (argc < 2)
    {
        times = 1000000;
    }
    else
    {
        times = std::stoull(argv[1]);
    }

    test_time(times);

    return 0;
}