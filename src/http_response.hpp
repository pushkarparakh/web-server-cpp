#pragma once
#include <string>
#include <unordered_map>
#include <sstream>

namespace http
{

    class Response
    {
    public:
        Response() = default;

        Response &status(int code, const std::string &reason)
        {
            this->statusCode = code;
            this->statusText = reason;
            return *this;
        }

        Response &header(const std::string &key, const std::string &value)
        {
            this->headers[key] = value;
            return *this;
        }

        Response &body(const std::string &content)
        {
            this->bodyContent = content;
            return *this;
        }

        [[nodiscard]] std::string build() const
        {
            std::ostringstream oss;
            oss << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n";

            if (headers.find("Content-Length") == headers.end())
            {
                oss << "Content-Length: " << bodyContent.size() << "\r\n";
            }

            for (const auto &[k, v] : headers)
            {
                oss << k << ": " << v << "\r\n";
            }

            oss << "Connection: close\r\n\r\n"
                << bodyContent;
            return oss.str();
        }

        static Response okHtml(const std::string &html)
        {
            return Response{}.status(200, "OK").header("Content-Type", "text/html; charset=utf-8").header("Server", "WebServerCpp/1.0").body(html);
        }

        static Response notFound()
        {
            return Response{}.status(404, "Not Found").header("Content-Type", "text/html; charset=utf-8").header("Server", "WebServerCpp/1.0").body("<html><body><h1>404 Not Found</h1></body></html>");
        }

        static Response internalError()
        {
            return Response{}.status(500, "Internal Server Error").header("Content-Type", "text/html; charset=utf-8").header("Server", "WebServerCpp/1.0").body("<html><body><h1>500 Internal Server Error</h1></body></html>");
        }

    private:
        int statusCode = 200;
        std::string statusText = "OK";
        std::unordered_map<std::string, std::string> headers;
        std::string bodyContent;
    };

}
