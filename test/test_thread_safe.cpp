#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <chrono> //测耗时

int gs_your_money = 0;
// 1/2/4/8 生成原子指令 CPU lock xadd  如果不是退化成互斥锁
// std::atomic<int> gs_your_money = 0;

int thread_count = 10; // 线程数量
int N = 1000000;       // 每个线程执行的次数

std::mutex gs_mutex;

void add_money()
{
    for (int i = 0; i < N; ++i)
    {
        std::lock_guard<std::mutex> lock(gs_mutex);
        gs_your_money++;
    }
}

int main()
{
    std::vector<std::thread> threads;

    // 创建 10 个线程
    for (int i = 0; i < thread_count; ++i)
    {
        threads.emplace_back(add_money);
    }

    // 等待所有线程执行完毕
    for (auto &t : threads)
    {
        t.join();
    }

    std::cout << gs_your_money << std::endl;

    return 0;
}