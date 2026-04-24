#pragma once
#include "threadpool.hpp"
#include <string>
#include <cstdint>
#include <atomic>

namespace server
{

    struct Config
    {
        uint16_t port = 8080;
        std::size_t numThreads = 4;
        std::string staticDir = "static";
        int backlog = 1024;
        int maxEvents = 256;
    };

    class Server
    {
    public:
        explicit Server(Config config);
        ~Server();

        Server(const Server &) = delete;
        Server &operator=(const Server &) = delete;

        void run();
        void stop();

    private:
        void createListenSocket();
        void setupEpoll();
        void handleConnection(int clientFd);
        static void setNonBlocking(int fd);

        Config config;
        int listenFd = -1;
        int epollFd = -1;
        std::atomic<bool> isRunning{false};
        ThreadPool pool;
    };

}
