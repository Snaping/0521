#pragma once
#include "Common.h"

class HistoryManager {
public:
    HistoryManager();
    ~HistoryManager();

    bool LoadHistory();
    bool SaveHistory();
    void AddRecord(const SpeedTestResult& result);
    const std::vector<SpeedTestResult>& GetHistory() const { return history; }
    void ClearHistory();

private:
    std::vector<SpeedTestResult> history;
    std::wstring GetHistoryFilePath();
};
