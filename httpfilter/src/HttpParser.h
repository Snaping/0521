#pragma once
#include "Common.h"

class HttpParser {
public:
    static bool parseRequest(const std::string& data, HttpRequest& request);
    static bool parseResponse(const std::string& data, HttpResponse& response);
    static bool parseHeaders(const std::string& headerStr, std::vector<HttpHeader>& headers);
    static std::string getHeader(const std::vector<HttpHeader>& headers, const std::string& name);
    static void setHeader(std::vector<HttpHeader>& headers, const std::string& name, const std::string& value);
    static void removeHeader(std::vector<HttpHeader>& headers, const std::string& name);
    static std::string buildRequest(const HttpRequest& request);
    static std::string buildResponse(const HttpResponse& response);
    static size_t findHeaderEnd(const std::string& data);
    static size_t getContentLength(const std::vector<HttpHeader>& headers);
    static bool isChunkedEncoding(const std::vector<HttpHeader>& headers);
    static std::string decodeChunked(const std::string& data);
};
