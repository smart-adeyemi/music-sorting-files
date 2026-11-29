#ifndef THREADPOOL
#define THREADPOOL

#include <thread>
#include <functional>
#include <vector>
#include <atomic>
#include <mutex>
#include <queue>
#include <condition_variable>

class ThreadPool{
    public:
        ThreadPool(size_t num_threads = std::thread::hardware_concurrency() / 2);
        ~ThreadPool();
        void enqueue(std::function<void()> task);
        void wait();

    private:
        std::vector<std::thread> threads_;
        std::queue<std::function<void()>> tasks_;
        std::mutex queue_mutex_;
        std::condition_variable cv_;
        bool stop_ = false;
        std::atomic<int> active_tasks_{0};
};

#endif