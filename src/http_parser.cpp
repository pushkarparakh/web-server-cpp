#include "http_parser.hpp"
#include <sstream>

namespace http
{

    std::optional<Request> parseRequest(std::string_view raw)
    {
        auto endOfHeaders = raw.find("\r\n\r\n");
        if (endOfHeaders == std::string_view::npos)
        {
            return std::nullopt;
        }

        Request req;
        std::istringstream stream{std::string(raw.substr(0, endOfHeaders))};
        std::string line;

        if (!std::getline(stream, line))
            return std::nullopt;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        std::istringstream reqLine{line};
        if (!(reqLine >> req.method >> req.path >> req.version))
        {
            return std::nullopt;
        }

        while (std::getline(stream, line))
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (line.empty())
                break;

            auto colonPos = line.find(':');
            if (colonPos == std::string::npos)
                continue;

            std::string key = line.substr(0, colonPos);
            std::string val = line.substr(colonPos + 1);

            auto startPos = val.find_first_not_of(' ');
            if (startPos != std::string::npos)
                val = val.substr(startPos);

            req.headers[key] = val;
        }

        if (req.path == "/")
            req.path = "/index.html";
        return req;
    }

}
