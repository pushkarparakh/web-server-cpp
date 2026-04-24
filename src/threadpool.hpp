#pragma once
#include <cstddef>
#include <functional>
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>

namespace server
{

    class ThreadPool
    {
    public:
        using Task = std::function<void()>;

        explicit ThreadPool(std::size_t numThreads = 0);
        ~ThreadPool();
        ThreadPool(const ThreadPool &) = delete;
        ThreadPool &operator=(const ThreadPool &) = delete;

        bool enqueue(Task task);
        void shutdown();
        [[nodiscard]] std::size_t size() const noexcept { return workers.size(); }

    private:
        void workerLoop();

        std::vector<std::thread> workers;
        std::queue<Task> tasks;
        std::mutex queueMutex;
        std::condition_variable condition;
        std::atomic<bool> isStopping{false};
    };

}
