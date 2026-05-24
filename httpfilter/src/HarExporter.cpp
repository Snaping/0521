#include "HarExporter.h"

std::string HarExporter::exportToHar(const std::vector<HttpTransaction>& transactions) {
    std::string har = "{\n";
    har += "  \"log\": " + buildHarLog(transactions) + "\n";
    har += "}";
    return har;
}

std::string HarExporter::escapeJson(const std::string& str) {
    std::string result;
    result.reserve(str.size());
    for (char c : str) {
        switch (c) {
            case '"':  result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\b': result += "\\b";  break;
            case '\f': result += "\\f";  break;
            case '\n': result += "\\n";  break;
            case '\r': result += "\\r";  break;
            case '\t': result += "\\t";  break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    sprintf_s(buf, "\\u%04x", c);
                    result += buf;
                } else {
                    result += c;
                }
        }
    }
    return result;
}

std::string HarExporter::formatHarTime(const SYSTEMTIME& st) {
    char buf[64];
    sprintf_s(buf, "%04d-%02d-%02dT%02d:%02d:%02d.%03dZ",
        st.wYear, st.wMonth, st.wDay,
        st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    return std::string(buf);
}

long long HarExporter::calculateDuration(const SYSTEMTIME& start, const SYSTEMTIME& end) {
    FILETIME ftStart, ftEnd;
    SystemTimeToFileTime(&start, &ftStart);
    SystemTimeToFileTime(&end, &ftEnd);

    ULARGE_INTEGER ulStart, ulEnd;
    ulStart.LowPart = ftStart.dwLowDateTime;
    ulStart.HighPart = ftStart.dwHighDateTime;
    ulEnd.LowPart = ftEnd.dwLowDateTime;
    ulEnd.HighPart = ftEnd.dwHighDateTime;

    return (long long)((ulEnd.QuadPart - ulStart.QuadPart) / 10000);
}

std::string HarExporter::buildHarLog(const std::vector<HttpTransaction>& transactions) {
    std::string log = "{\n";
    log += "    \"version\": \"1.2\",\n";
    log += "    \"creator\": {\n";
    log += "      \"name\": \"HttpFilter\",\n";
    log += "      \"version\": \"1.0.0\"\n";
    log += "    },\n";
    log += "    \"entries\": [\n";

    for (size_t i = 0; i < transactions.size(); i++) {
        log += buildHarEntry(transactions[i]);
        if (i < transactions.size() - 1) log += ",";
        log += "\n";
    }

    log += "    ]\n";
    log += "  }";
    return log;
}

std::string HarExporter::buildHarEntry(const HttpTransaction& tx) {
    std::string entry = "      {\n";
    entry += "        \"startedDateTime\": \"" + escapeJson(formatHarTime(tx.request.startTime)) + "\",\n";

    long long duration = 0;
    if (tx.hasResponse) {
        duration = calculateDuration(tx.request.startTime, tx.response.endTime);
    }
    entry += "        \"time\": " + std::to_string(duration) + ",\n";

    entry += "        \"request\": " + buildHarRequest(tx.request) + ",\n";

    if (tx.hasResponse) {
        entry += "        \"response\": " + buildHarResponse(tx.response) + ",\n";
    } else {
        entry += "        \"response\": {},\n";
    }

    entry += "        \"cache\": {},\n";
    entry += "        \"timings\": {\n";
    entry += "          \"blocked\": -1,\n";
    entry += "          \"dns\": -1,\n";
    entry += "          \"connect\": -1,\n";
    entry += "          \"send\": 0,\n";
    entry += "          \"wait\": " + std::to_string(duration) + ",\n";
    entry += "          \"receive\": 0,\n";
    entry += "          \"ssl\": -1\n";
    entry += "        }\n";
    entry += "      }";

    return entry;
}

std::string HarExporter::buildHarRequest(const HttpRequest& req) {
    std::string request = "{\n";
    request += "          \"method\": \"" + escapeJson(req.method) + "\",\n";
    request += "          \"url\": \"" + escapeJson(req.url) + "\",\n";
    request += "          \"httpVersion\": \"" + escapeJson(req.protocol) + "\",\n";
    request += "          \"headers\": " + buildHarHeaders(req.headers) + ",\n";
    request += "          \"queryString\": [],\n";
    request += "          \"cookies\": [],\n";

    if (!req.body.empty()) {
        request += "          \"postData\": {\n";
        request += "            \"mimeType\": \"text/plain\",\n";
        request += "            \"text\": \"" + escapeJson(req.body) + "\"\n";
        request += "          },\n";
    }

    request += "          \"headersSize\": " + std::to_string(req.raw.size() - req.body.size()) + ",\n";
    request += "          \"bodySize\": " + std::to_string(req.body.size()) + "\n";
    request += "        }";

    return request;
}

std::string HarExporter::buildHarResponse(const HttpResponse& resp) {
    std::string response = "{\n";
    response += "          \"status\": " + std::to_string(resp.statusCode) + ",\n";
    response += "          \"statusText\": \"" + escapeJson(resp.statusText) + "\",\n";
    response += "          \"httpVersion\": \"" + escapeJson(resp.protocol) + "\",\n";
    response += "          \"headers\": " + buildHarHeaders(resp.headers) + ",\n";
    response += "          \"cookies\": [],\n";

    std::string contentType;
    for (const auto& h : resp.headers) {
        if (_stricmp(h.name.c_str(), "Content-Type") == 0) {
            contentType = h.value;
            break;
        }
    }

    response += "          \"content\": {\n";
    response += "            \"size\": " + std::to_string(resp.bodySize) + ",\n";
    response += "            \"mimeType\": \"" + escapeJson(contentType) + "\",\n";
    response += "            \"text\": \"" + escapeJson(resp.body) + "\"\n";
    response += "          },\n";

    response += "          \"redirectURL\": \"\",\n";
    response += "          \"headersSize\": " + std::to_string(resp.raw.size() - resp.body.size()) + ",\n";
    response += "          \"bodySize\": " + std::to_string(resp.bodySize) + "\n";
    response += "        }";

    return response;
}

std::string HarExporter::buildHarHeaders(const std::vector<HttpHeader>& headers) {
    std::string result = "[\n";
    for (size_t i = 0; i < headers.size(); i++) {
        result += "            {\n";
        result += "              \"name\": \"" + escapeJson(headers[i].name) + "\",\n";
        result += "              \"value\": \"" + escapeJson(headers[i].value) + "\"\n";
        result += "            }";
        if (i < headers.size() - 1) result += ",";
        result += "\n";
    }
    result += "          ]";
    return result;
}
