#include "HttpParser.h"
#include <algorithm>

bool HttpParser::parseRequest(const std::string& data, HttpRequest& request) {
    size_t headerEnd = findHeaderEnd(data);
    if (headerEnd == std::string::npos) return false;

    std::string headerSection = data.substr(0, headerEnd);
    request.raw = data;

    size_t firstLineEnd = headerSection.find("\r\n");
    if (firstLineEnd == std::string::npos) return false;

    std::string firstLine = headerSection.substr(0, firstLineEnd);
    size_t methodEnd = firstLine.find(' ');
    if (methodEnd == std::string::npos) return false;

    request.method = firstLine.substr(0, methodEnd);

    size_t urlEnd = firstLine.find(' ', methodEnd + 1);
    if (urlEnd == std::string::npos) return false;

    request.url = firstLine.substr(methodEnd + 1, urlEnd - methodEnd - 1);
    request.protocol = firstLine.substr(urlEnd + 1);

    std::string headerStr = headerSection.substr(firstLineEnd + 2);
    if (!parseHeaders(headerStr, request.headers)) return false;

    size_t bodyStart = headerEnd + 4;
    if (bodyStart < data.size()) {
        if (isChunkedEncoding(request.headers)) {
            request.body = decodeChunked(data.substr(bodyStart));
        } else {
            request.body = data.substr(bodyStart);
        }
    }

    std::string host = getHeader(request.headers, "Host");
    size_t colonPos = host.find(':');
    if (colonPos != std::string::npos) {
        request.host = host.substr(0, colonPos);
        request.port = (uint16_t)std::stoi(host.substr(colonPos + 1));
    } else {
        request.host = host;
        request.port = request.isHttps ? 443 : 80;
    }

    if (!request.url.empty() && request.url[0] == '/') {
        request.path = request.url;
    } else {
        size_t pathStart = request.url.find('/', 8);
        if (pathStart != std::string::npos) {
            request.path = request.url.substr(pathStart);
        } else {
            request.path = "/";
        }
    }

    return true;
}

bool HttpParser::parseResponse(const std::string& data, HttpResponse& response) {
    size_t headerEnd = findHeaderEnd(data);
    if (headerEnd == std::string::npos) return false;

    std::string headerSection = data.substr(0, headerEnd);
    response.raw = data;

    size_t firstLineEnd = headerSection.find("\r\n");
    if (firstLineEnd == std::string::npos) return false;

    std::string firstLine = headerSection.substr(0, firstLineEnd);
    size_t protoEnd = firstLine.find(' ');
    if (protoEnd == std::string::npos) return false;

    response.protocol = firstLine.substr(0, protoEnd);

    size_t statusEnd = firstLine.find(' ', protoEnd + 1);
    if (statusEnd == std::string::npos) {
        response.statusCode = std::stoi(firstLine.substr(protoEnd + 1));
        response.statusText = "";
    } else {
        response.statusCode = std::stoi(firstLine.substr(protoEnd + 1, statusEnd - protoEnd - 1));
        response.statusText = firstLine.substr(statusEnd + 1);
    }

    std::string headerStr = headerSection.substr(firstLineEnd + 2);
    if (!parseHeaders(headerStr, response.headers)) return false;

    size_t bodyStart = headerEnd + 4;
    if (bodyStart < data.size()) {
        if (isChunkedEncoding(response.headers)) {
            response.body = decodeChunked(data.substr(bodyStart));
        } else {
            response.body = data.substr(bodyStart);
        }
    }
    response.bodySize = response.body.size();

    return true;
}

bool HttpParser::parseHeaders(const std::string& headerStr, std::vector<HttpHeader>& headers) {
    headers.clear();
    size_t pos = 0;

    while (pos < headerStr.size()) {
        size_t lineEnd = headerStr.find("\r\n", pos);
        if (lineEnd == std::string::npos) break;

        std::string line = headerStr.substr(pos, lineEnd - pos);
        if (line.empty()) break;

        size_t colonPos = line.find(':');
        if (colonPos != std::string::npos) {
            HttpHeader header;
            header.name = line.substr(0, colonPos);
            size_t valueStart = colonPos + 1;
            while (valueStart < line.size() && line[valueStart] == ' ') valueStart++;
            header.value = line.substr(valueStart);
            headers.push_back(header);
        }

        pos = lineEnd + 2;
    }

    return true;
}

std::string HttpParser::getHeader(const std::vector<HttpHeader>& headers, const std::string& name) {
    for (const auto& h : headers) {
        if (_stricmp(h.name.c_str(), name.c_str()) == 0) {
            return h.value;
        }
    }
    return "";
}

void HttpParser::setHeader(std::vector<HttpHeader>& headers, const std::string& name, const std::string& value) {
    for (auto& h : headers) {
        if (_stricmp(h.name.c_str(), name.c_str()) == 0) {
            h.value = value;
            return;
        }
    }
    headers.push_back({name, value});
}

void HttpParser::removeHeader(std::vector<HttpHeader>& headers, const std::string& name) {
    auto it = std::remove_if(headers.begin(), headers.end(),
        [&name](const HttpHeader& h) {
            return _stricmp(h.name.c_str(), name.c_str()) == 0;
        });
    headers.erase(it, headers.end());
}

std::string HttpParser::buildRequest(const HttpRequest& request) {
    std::string result;
    result += request.method + " " + request.path + " " + request.protocol + "\r\n";
    for (const auto& h : request.headers) {
        result += h.name + ": " + h.value + "\r\n";
    }
    result += "\r\n";
    result += request.body;
    return result;
}

std::string HttpParser::buildResponse(const HttpResponse& response) {
    std::string result;
    result += response.protocol + " " + std::to_string(response.statusCode) + " " + response.statusText + "\r\n";
    for (const auto& h : response.headers) {
        result += h.name + ": " + h.value + "\r\n";
    }
    result += "\r\n";
    result += response.body;
    return result;
}

size_t HttpParser::findHeaderEnd(const std::string& data) {
    return data.find("\r\n\r\n");
}

size_t HttpParser::getContentLength(const std::vector<HttpHeader>& headers) {
    std::string len = getHeader(headers, "Content-Length");
    if (len.empty()) return 0;
    try {
        return std::stoul(len);
    } catch (...) {
        return 0;
    }
}

bool HttpParser::isChunkedEncoding(const std::vector<HttpHeader>& headers) {
    std::string encoding = getHeader(headers, "Transfer-Encoding");
    return _stricmp(encoding.c_str(), "chunked") == 0;
}

std::string HttpParser::decodeChunked(const std::string& data) {
    std::string result;
    size_t pos = 0;

    while (pos < data.size()) {
        size_t lineEnd = data.find("\r\n", pos);
        if (lineEnd == std::string::npos) break;

        std::string sizeStr = data.substr(pos, lineEnd - pos);
        size_t chunkSize = 0;
        try {
            chunkSize = std::stoul(sizeStr, nullptr, 16);
        } catch (...) {
            break;
        }

        if (chunkSize == 0) break;

        pos = lineEnd + 2;
        if (pos + chunkSize > data.size()) break;

        result += data.substr(pos, chunkSize);
        pos += chunkSize + 2;
    }

    return result;
}

std::string HttpTransaction::getContentType() const {
    if (!hasResponse) return "";
    for (const auto& h : response.headers) {
        if (_stricmp(h.name.c_str(), "Content-Type") == 0) {
            size_t semicolon = h.value.find(';');
            if (semicolon != std::string::npos) {
                return h.value.substr(0, semicolon);
            }
            return h.value;
        }
    }
    return "";
}
