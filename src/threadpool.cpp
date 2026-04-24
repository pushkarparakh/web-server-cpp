#include "threadpool.hpp"
#include <iostream>

namespace server
{

    ThreadPool::ThreadPool(std::size_t numThreads)
    {
        if (numThreads == 0)
        {
            numThreads = std::thread::hardware_concurrency();
            if (numThreads == 0)
                numThreads = 4;
        }

        workers.reserve(numThreads);
        for (std::size_t i = 0; i < numThreads; ++i)
        {
            workers.emplace_back(&ThreadPool::workerLoop, this);
        }
    }

    bool ThreadPool::enqueue(Task task)
    {
        if (isStopping.load(std::memory_order_relaxed))
            return false;

        {
            std::lock_guard lock(queueMutex);
            tasks.push(std::move(task));
        }
        condition.notify_one();
        return true;
    }

    void ThreadPool::shutdown()
    {
        isStopping.store(true, std::memory_order_release);
        condition.notify_all();

        for (auto &worker : workers)
        {
            if (worker.joinable())
                worker.join();
        }
    }

    ThreadPool::~ThreadPool()
    {
        if (!isStopping.load(std::memory_order_acquire))
        {
            shutdown();
        }
    }

    void ThreadPool::workerLoop()
    {
        while (true)
        {
            Task task;
            {
                std::unique_lock lock(queueMutex);
                condition.wait(lock, [this]
                               { return isStopping.load(std::memory_order_acquire) || !tasks.empty(); });

                if (isStopping.load(std::memory_order_acquire) && tasks.empty())
                {
                    return;
                }

                task = std::move(tasks.front());
                tasks.pop();
            }
            task();
        }
    }

}
