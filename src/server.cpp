#include "server.hpp"
#include "http_parser.hpp"
#include "http_response.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <cstring>
#include <cerrno>
#include <stdexcept>
#include <filesystem>

#include <sys/socket.h>
#include <sys/epoll.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>

namespace server
{

    Server::Server(Config configObj)
        : config(std::move(configObj)),
          pool(config.numThreads)
    {
        ::signal(SIGPIPE, SIG_IGN);
        createListenSocket();
        setupEpoll();
    }

    Server::~Server()
    {
        stop();
        if (epollFd >= 0)
            ::close(epollFd);
        if (listenFd >= 0)
            ::close(listenFd);
    }

    void Server::setNonBlocking(int fd)
    {
        int flags = ::fcntl(fd, F_GETFL, 0);
        if (flags < 0)
            throw std::runtime_error("fcntl get failed");
        if (::fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0)
        {
            throw std::runtime_error("fcntl set failed");
        }
    }

    void Server::createListenSocket()
    {
        listenFd = ::socket(AF_INET, SOCK_STREAM, 0);
        if (listenFd < 0)
            throw std::runtime_error("socket creation failed");

        int opt = 1;
        ::setsockopt(listenFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        ::setsockopt(listenFd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));

        sockaddr_in serverAddress{};
        serverAddress.sin_family = AF_INET;
        serverAddress.sin_addr.s_addr = INADDR_ANY;
        serverAddress.sin_port = htons(config.port);

        if (::bind(listenFd, reinterpret_cast<sockaddr *>(&serverAddress), sizeof(serverAddress)) < 0)
        {
            throw std::runtime_error("bind failed");
        }

        setNonBlocking(listenFd);

        if (::listen(listenFd, config.backlog) < 0)
        {
            throw std::runtime_error("listen failed");
        }
    }

    void Server::setupEpoll()
    {
        epollFd = ::epoll_create1(0);
        if (epollFd < 0)
            throw std::runtime_error("epoll create failed");

        epoll_event event{};
        event.events = EPOLLIN;
        event.data.fd = listenFd;
        if (::epoll_ctl(epollFd, EPOLL_CTL_ADD, listenFd, &event) < 0)
        {
            throw std::runtime_error("epoll add failed");
        }
    }

    void Server::run()
    {
        isRunning.store(true, std::memory_order_release);
        std::vector<epoll_event> events(config.maxEvents);

        std::cout << "Server running on port " << config.port << std::endl;

        while (isRunning.load(std::memory_order_acquire))
        {
            int readyCount = ::epoll_wait(epollFd, events.data(), static_cast<int>(events.size()), 200);

            if (readyCount < 0)
            {
                if (errno == EINTR)
                    continue;
                break;
            }

            for (int i = 0; i < readyCount; ++i)
            {
                if (events[i].data.fd == listenFd)
                {
                    while (true)
                    {
                        sockaddr_in clientAddress{};
                        socklen_t clientLen = sizeof(clientAddress);
                        int clientFd = ::accept(listenFd, reinterpret_cast<sockaddr *>(&clientAddress), &clientLen);

                        if (clientFd < 0)
                        {
                            if (errno == EAGAIN || errno == EWOULDBLOCK)
                                break;
                            break;
                        }

                        pool.enqueue([this, clientFd]
                                     { handleConnection(clientFd); });
                    }
                }
            }
        }
    }

    void Server::stop()
    {
        if (isRunning.exchange(false))
        {
            pool.shutdown();
        }
    }

    void Server::handleConnection(int clientFd)
    {
        constexpr std::size_t bufferSize = 8192;
        char buffer[bufferSize];

        ssize_t bytesRead = ::recv(clientFd, buffer, bufferSize - 1, 0);
        if (bytesRead <= 0)
        {
            ::close(clientFd);
            return;
        }
        buffer[bytesRead] = '\0';

        auto request = http::parseRequest(std::string_view(buffer, bytesRead));
        std::string responseString;

        if (!request)
        {
            responseString = http::Response::internalError().build();
        }
        else
        {
            namespace fs = std::filesystem;
            fs::path targetPath = fs::path(config.staticDir) / request->path.substr(1);

            if (fs::exists(targetPath) && fs::is_regular_file(targetPath))
            {
                std::ifstream fileStream(targetPath, std::ios::binary);
                std::ostringstream contentStream;
                contentStream << fileStream.rdbuf();
                responseString = http::Response::okHtml(contentStream.str()).build();
            }
            else
            {
                responseString = http::Response::notFound().build();
            }
        }

        std::size_t totalBytesSent = 0;
        while (totalBytesSent < responseString.size())
        {
            ssize_t bytesSent = ::send(clientFd, responseString.data() + totalBytesSent, responseString.size() - totalBytesSent, MSG_NOSIGNAL);
            if (bytesSent <= 0)
                break;
            totalBytesSent += bytesSent;
        }

        ::close(clientFd);
    }

}
