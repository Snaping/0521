#pragma once
#include "Common.h"
#include <vector>
#include <string>

class HarExporter {
public:
    static std::string exportToHar(const std::vector<HttpTransaction>& transactions);

private:
    static std::string escapeJson(const std::string& str);
    static std::string formatHarTime(const SYSTEMTIME& st);
    static std::string buildHarLog(const std::vector<HttpTransaction>& transactions);
    static std::string buildHarEntry(const HttpTransaction& tx);
    static std::string buildHarRequest(const HttpRequest& req);
    static std::string buildHarResponse(const HttpResponse& resp);
    static std::string buildHarHeaders(const std::vector<HttpHeader>& headers);
    static long long calculateDuration(const SYSTEMTIME& start, const SYSTEMTIME& end);
};
