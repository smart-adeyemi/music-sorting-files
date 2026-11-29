#include "threadpool.h"

//Source: https://www.geeksforgeeks.org/cpp/thread-pool-in-cpp/

ThreadPool::ThreadPool(size_t num_threads)
{
    for (size_t i = 0; i < num_threads; ++i) {
        threads_.emplace_back([this] {
            while (true) {
                std::function<void()> task;
                {
                    std::unique_lock<std::mutex> lock(queue_mutex_);
                    cv_.wait(lock, [this] {
                        return !tasks_.empty() || stop_;
                    });
                    if (stop_ && tasks_.empty()) {
                        return;
                    }
                    task = std::move(tasks_.front());
                    tasks_.pop();
                }
                task();
            }
        });
    }
}

ThreadPool::~ThreadPool()
{
    {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        stop_ = true;
    }
    cv_.notify_all();
    for (auto& thread : threads_) {
        thread.join();
    }
}

void ThreadPool::enqueue(std::function<void()> task)
{
    {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        tasks_.emplace([this, task = std::move(task)]() {
            active_tasks_++;
            task();
            active_tasks_--;
        });
    }
    cv_.notify_one();
}

void ThreadPool::wait() {
    while (true) 
    {
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            if (tasks_.empty() && active_tasks_ == 0) break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}