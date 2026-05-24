#ifndef TRAFFIC_H
#define TRAFFIC_H

#include "common.h"

class TrafficManager {
public:
    static TrafficManager& GetInstance();
    
    void AddUploadBytes(__int64 bytes);
    void AddDownloadBytes(__int64 bytes);
    
    void SetMaxUploadSpeed(__int64 bytesPerSec);
    void SetMaxDownloadSpeed(__int64 bytesPerSec);
    void SetRateLimitEnabled(bool enabled);
    
    __int64 GetTotalUpload() const;
    __int64 GetTotalDownload() const;
    __int64 GetUploadSpeed() const;
    __int64 GetDownloadSpeed() const;
    
    bool AllowUpload(__int64 bytes);
    bool AllowDownload(__int64 bytes);
    
    void UpdateSpeed();
    void ResetStats();
    
private:
    TrafficManager();
    
    __int64 m_totalUpload;
    __int64 m_totalDownload;
    __int64 m_maxUploadSpeed;
    __int64 m_maxDownloadSpeed;
    
    __int64 m_uploadSpeed;
    __int64 m_downloadSpeed;
    
    __int64 m_lastUploadBytes;
    __int64 m_lastDownloadBytes;
    DWORD m_lastUpdateTime;
    
    bool m_rateLimitEnabled;
    mutable std::mutex m_mutex;
};

#endif
