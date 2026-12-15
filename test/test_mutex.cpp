#include <mutex.h>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <latch>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

// - const：表示对象不能通过这个变量名被修改。
// - constexpr：表示该值必须能够在编译期确定（对于变量而言）。
//constexpr int THREAD_COUNT = 8;  // 固定的编译期参数
// const int result = getValue();  // 运行时得到，但不再修改
constexpr int RUNS = 7;
uint64_t g_Counter = 0;
std::uint64_t g_target = 0;

class Spinlock
{
public:
    using Lock = std::lock_guard<Spinlock>;

    Spinlock() noexcept = default;
    ~Spinlock() noexcept = default;

    // 禁用拷贝和赋值
    Spinlock(const Spinlock &) = delete;
    Spinlock &operator=(const Spinlock &) = delete;

    void lock() noexcept
    {
        // 为什么不一直使用 test_and_set()？
        //  因为 test_and_set() 是读写原子操作，会尝试修改标志位。
        //  多个线程不断执行它，会增加缓存一致性通信压力。
        //  而 test() 只读取标志位，能够减少不必要的写操作。
        //  这种设计也叫作 Test-and-Test-and-Set（TTAS）自旋锁。
        while (m_mutex.test_and_set(std::memory_order_acquire))
        {
            while (m_mutex.test(std::memory_order_relaxed))
            {
                cpu_relax();
            }
        }
    }

    [[nodiscard]] bool try_lock() noexcept
    {
        return !m_mutex.test_and_set(std::memory_order_acquire);
    }

    void unlock() noexcept
    {
        m_mutex.clear(std::memory_order_release);
    }

private:
    // std::atomic_flag 是一个原子标志位。
    std::atomic_flag m_mutex = ATOMIC_FLAG_INIT;
};

uint64_t OperationsForThread(
    std::size_t thread_index,
    std::size_t thread_count)
{
    // 计算每个线程的操作量
    const uint64_t base = g_target / thread_count;
    // 计算每个现成的剩余操作量
    const uint64_t remainder = g_target % thread_count;
    // 如果线程编号小于剩余操作数，就额外分配 1 次。
    // 否则额外分配 0 次。
     return base + (thread_index < remainder ? 1 : 0);
}

template <typename Operation>
std::chrono::nanoseconds BenchmarkThreads(
    std::size_t thread_count,
    Operation&& operation)
{   
    // 是将 std::size_t 转换为 std::ptrdiff_t。
    // 因为 std::latch 构造函数接收的是 std::ptrdiff_t 类型。
    std::latch ready(static_cast<std::ptrdiff_t>(thread_count));
    std::latch start_gate(1);
    std::latch finished(static_cast<std::ptrdiff_t>(thread_count));

    std::vector<std::thread> threads;
    threads.reserve(thread_count);

    for (std::size_t thread_index = 0;
         thread_index < thread_count;
         ++thread_index)
    {
        threads.emplace_back([&, thread_index]()
        {
            ready.count_down();

            start_gate.wait();

            operation(
                thread_index,
                OperationsForThread(thread_index, thread_count)
            );

            finished.count_down();
        });
    }

    ready.wait();

    const auto begin = std::chrono::steady_clock::now();

    start_gate.count_down();

    finished.wait();

    const auto end = std::chrono::steady_clock::now();

    for (std::thread& thread : threads)
    {
        thread.join();
    }

    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        end - begin
    );
}

template <typename Mutex>
std::chrono::nanoseconds BenchmarkMutex(std::size_t thread_count)
{
    Mutex mutex;

    g_Counter = 0;

    const auto elapsed = BenchmarkThreads(
        thread_count,
        [&mutex](std::size_t, uint64_t operations)
        {
            for (uint64_t index = 0; index < operations; ++index)
            {
                std::lock_guard<Mutex> lock(mutex);
                ++g_Counter;
            }
        }
    );

    if (g_Counter != g_target)
    {
        throw std::runtime_error("mutex correctness check failed");
    }

    return elapsed;
}

template <typename Benchmark>
double Run(Benchmark&& benchmark)
{
    long double total_nanoseconds = 0.0L;

    for (int run = 0; run < RUNS; ++run)
    {
        total_nanoseconds +=
            static_cast<long double>(benchmark().count());
    }

    return static_cast<double>(total_nanoseconds / RUNS);
}

void PrintResult(std::string_view name, double total_nanoseconds)
{
    const double nanoseconds_per_operation =
        total_nanoseconds / static_cast<double>(g_target);

    std::cout << std::left << std::setw(30) << name
              << std::right << total_nanoseconds
              << " ns total, "
              << nanoseconds_per_operation
              << " ns/op\n";
}

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        std::cerr << "Usage: ./test_mutex count\n";
        return EXIT_FAILURE;
    }
    //std::stoull() 将字符串转换成无符号长整数。
    g_target = std::stoull(argv[1]);

    std::cout << std::fixed << std::setprecision(2);

    std::cout << "operations: " << g_target
              << " average of " << RUNS << " runs\n\n";

    const std::vector<std::size_t> thread_counts = {1, 2, 4, 8, 10};

    for (const std::size_t thread_count : thread_counts)
    {
        std::cout << "threads: " << thread_count << '\n';

        PrintResult(
            "pthread_spinlock::Spinlock",
            Run([&]() {
              return BenchmarkMutex<codes::Spinlock>(thread_count);
            })
        );

        PrintResult(
            "atomic_flag::Spinlock",
            Run([&]() {
                return BenchmarkMutex<Spinlock>(thread_count);
            })
        );

        PrintResult(
            "std::mutex",
            Run([&]() {
                return BenchmarkMutex<std::mutex>(thread_count);
            })
        );

        std::cout << '\n';
    }

    return EXIT_SUCCESS;
}