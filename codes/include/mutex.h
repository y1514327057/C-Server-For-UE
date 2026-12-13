#ifndef YTS_INCLUDE_YTS_MUTEX_H
#define YTS_INCLUDE_YTS_MUTEX_H

#include <atomic>
#include <mutex>

#if defined(__x86_64__) || defined(__i386__)
#include <immintrin.h>

#elif defined(__aarch64__) || defined(__arm__)
#include <arm_acle.h>
#endif

#if defined(__linux__) && defined(__GLIBC__)
#include <pthread.h>
#endif

// 在 CPU 自旋等待期间，执行适合当前架构的提示指令。
// x86	_mm_pause()	告诉处理器当前处于自旋等待
// ARM	yield	提示处理器当前线程暂时让出执行机会

// x86 和 ARM 都是 CPU 指令集架构（Instruction Set Architecture，ISA
// 对比	x86 / x86-64	ARM / AArch64
//  主要架构	Intel、AMD 处理器	ARM 架构处理器
//  指令风格	CISC	RISC
//  常见设备	PC、服务器	手机、嵌入式、部分服务器
//  自旋提示指令	PAUSE	YIELD

// 这里的 CISC 和 RISC 是指令集设计风格：
// - CISC：复杂指令集计算机。
// - RISC：精简指令集计算机。
inline void cpu_relax() noexcept
{
#if defined(__x86_64__) || defined(__i386__)
    _mm_pause();
#elif defined(__aarch64__) || defined(__arm__)
    yield();
#endif
}

namespace codes
{

#if defined(__linux__) && defined(__GLIBC__)

    class Spinlock
    {
    public:
        // 初始化锁
        // PTHREAD_PROCESS_PRIVATE表示该锁用于同一进程内的线程同步。
        Spinlock() noexcept
        {
            pthread_spin_init(&m_mutex, PTHREAD_PROCESS_PRIVATE);
        }
        // 摧毁锁
        ~Spinlock() noexcept
        {
            pthread_spin_destroy(&m_mutex);
        }
        // 不可拷贝、不可赋值
        Spinlock(const Spinlock &) = delete;

        Spinlock &operator=(const Spinlock &) = delete;

        void lock() noexcept
        {
            pthread_spin_lock(&m_mutex);
        }

        void unlock() noexcept
        {
            pthread_spin_unlock(&m_mutex);
        }

    private:
        pthread_spinlock_t m_mutex{};
    };
#else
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

#endif

}

#endif