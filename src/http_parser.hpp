#pragma once
#include <string>
#include <string_view>
#include <unordered_map>
#include <optional>

namespace http
{

    struct Request
    {
        std::string method;
        std::string path;
        std::string version;
        std::unordered_map<std::string, std::string> headers;
    };

    std::optional<Request> parseRequest(std::string_view raw);

}
