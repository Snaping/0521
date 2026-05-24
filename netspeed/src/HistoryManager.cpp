#include "HistoryManager.h"
#include <sstream>
#include <iomanip>

HistoryManager::HistoryManager() {}

HistoryManager::~HistoryManager() {}

static std::string WstringToUTF8(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    
    int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), static_cast<int>(wstr.size()), 
        nullptr, 0, nullptr, nullptr);
    
    std::string strTo(sizeNeeded, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), static_cast<int>(wstr.size()), 
        &strTo[0], sizeNeeded, nullptr, nullptr);
    
    return strTo;
}

std::wstring HistoryManager::GetHistoryFilePath() {
    wchar_t appDataPath[MAX_PATH];
    if (GetEnvironmentVariableW(L"APPDATA", appDataPath, MAX_PATH) == 0) {
        return L"netspeed_history.dat";
    }
    return std::wstring(appDataPath) + L"\\NetSpeedTester\\history.dat";
}

bool HistoryManager::LoadHistory() {
    std::wstring filePath = GetHistoryFilePath();
    std::string filePathAnsi = WstringToUTF8(filePath);
    std::ifstream file(filePathAnsi, std::ios::binary);
    
    if (!file.is_open()) {
        return false;
    }

    history.clear();
    
    size_t count;
    file.read(reinterpret_cast<char*>(&count), sizeof(count));

    for (size_t i = 0; i < count && file.good(); i++) {
        SpeedTestResult result;
        
        size_t nameLen;
        file.read(reinterpret_cast<char*>(&nameLen), sizeof(nameLen));
        std::vector<wchar_t> nameBuf(nameLen);
        file.read(reinterpret_cast<char*>(nameBuf.data()), nameLen * sizeof(wchar_t));
        result.serverName.assign(nameBuf.begin(), nameBuf.end());

        file.read(reinterpret_cast<char*>(&result.downloadSpeed), sizeof(result.downloadSpeed));
        file.read(reinterpret_cast<char*>(&result.uploadSpeed), sizeof(result.uploadSpeed));
        file.read(reinterpret_cast<char*>(&result.latency), sizeof(result.latency));
        file.read(reinterpret_cast<char*>(&result.jitter), sizeof(result.jitter));
        file.read(reinterpret_cast<char*>(&result.packetLoss), sizeof(result.packetLoss));
        
        time_t ts;
        file.read(reinterpret_cast<char*>(&ts), sizeof(ts));
        result.timestamp = std::chrono::system_clock::from_time_t(ts);

        if (file.good()) {
            history.push_back(result);
        }
    }

    file.close();
    return true;
}

bool HistoryManager::SaveHistory() {
    std::wstring filePath = GetHistoryFilePath();
    
    size_t lastSlash = filePath.find_last_of(L'\\');
    if (lastSlash != std::wstring::npos) {
        std::wstring dir = filePath.substr(0, lastSlash);
        CreateDirectoryW(dir.c_str(), nullptr);
    }

    std::string filePathAnsi = WstringToUTF8(filePath);
    std::ofstream file(filePathAnsi, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    size_t count = history.size();
    file.write(reinterpret_cast<const char*>(&count), sizeof(count));

    for (const auto& result : history) {
        size_t nameLen = result.serverName.size();
        file.write(reinterpret_cast<const char*>(&nameLen), sizeof(nameLen));
        file.write(reinterpret_cast<const char*>(result.serverName.data()), nameLen * sizeof(wchar_t));

        file.write(reinterpret_cast<const char*>(&result.downloadSpeed), sizeof(result.downloadSpeed));
        file.write(reinterpret_cast<const char*>(&result.uploadSpeed), sizeof(result.uploadSpeed));
        file.write(reinterpret_cast<const char*>(&result.latency), sizeof(result.latency));
        file.write(reinterpret_cast<const char*>(&result.jitter), sizeof(result.jitter));
        file.write(reinterpret_cast<const char*>(&result.packetLoss), sizeof(result.packetLoss));
        
        time_t ts = std::chrono::system_clock::to_time_t(result.timestamp);
        file.write(reinterpret_cast<const char*>(&ts), sizeof(ts));
    }

    file.close();
    return true;
}

void HistoryManager::AddRecord(const SpeedTestResult& result) {
    history.insert(history.begin(), result);
    
    if (history.size() > 50) {
        history.resize(50);
    }
    
    SaveHistory();
}

void HistoryManager::ClearHistory() {
    history.clear();
    SaveHistory();
}
