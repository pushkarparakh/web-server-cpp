#include "server.hpp"
#include <iostream>
#include <csignal>
#include <cstdlib>
#include <memory>

static std::unique_ptr<server::Server> globalServer;

static void shutdownHandler(int signalNumber)
{
    std::cout << "\nCaught signal " << signalNumber << ", shutting down...\n";
    if (globalServer)
        globalServer->stop();
}

int main(int argc, char *argv[])
{
    server::Config settings;

    if (argc >= 2)
        settings.port = static_cast<uint16_t>(std::atoi(argv[1]));
    if (argc >= 3)
        settings.numThreads = static_cast<std::size_t>(std::atoi(argv[2]));

    std::signal(SIGINT, shutdownHandler);
    std::signal(SIGTERM, shutdownHandler);

    try
    {
        globalServer = std::make_unique<server::Server>(settings);
        globalServer->run();
    }
    catch (const std::exception &error)
    {
        std::cerr << "Fatal error: " << error.what() << "\n";
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
