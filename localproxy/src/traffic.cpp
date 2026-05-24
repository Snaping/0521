#include "traffic.h"

TrafficManager::TrafficManager() 
    : m_totalUpload(0), m_totalDownload(0),
      m_maxUploadSpeed(1024 * 1024), m_maxDownloadSpeed(1024 * 1024),
      m_uploadSpeed(0), m_downloadSpeed(0),
      m_lastUploadBytes(0), m_lastDownloadBytes(0),
      m_lastUpdateTime(GetTickCount()),
      m_rateLimitEnabled(false) {
}

TrafficManager& TrafficManager::GetInstance() {
    static TrafficManager instance;
    return instance;
}

void TrafficManager::AddUploadBytes(__int64 bytes) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_totalUpload += bytes;
}

void TrafficManager::AddDownloadBytes(__int64 bytes) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_totalDownload += bytes;
}

void TrafficManager::SetMaxUploadSpeed(__int64 bytesPerSec) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_maxUploadSpeed = bytesPerSec;
}

void TrafficManager::SetMaxDownloadSpeed(__int64 bytesPerSec) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_maxDownloadSpeed = bytesPerSec;
}

void TrafficManager::SetRateLimitEnabled(bool enabled) {
    m_rateLimitEnabled = enabled;
}

__int64 TrafficManager::GetTotalUpload() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_totalUpload;
}

__int64 TrafficManager::GetTotalDownload() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_totalDownload;
}

__int64 TrafficManager::GetUploadSpeed() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_uploadSpeed;
}

__int64 TrafficManager::GetDownloadSpeed() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_downloadSpeed;
}

bool TrafficManager::AllowUpload(__int64 bytes) {
    if (!m_rateLimitEnabled) {
        return true;
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    return (m_uploadSpeed + bytes) <= m_maxUploadSpeed;
}

bool TrafficManager::AllowDownload(__int64 bytes) {
    if (!m_rateLimitEnabled) {
        return true;
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    return (m_downloadSpeed + bytes) <= m_maxDownloadSpeed;
}

void TrafficManager::UpdateSpeed() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    DWORD currentTime = GetTickCount();
    DWORD elapsed = currentTime - m_lastUpdateTime;
    
    if (elapsed >= 1000) {
        __int64 uploadDiff = m_totalUpload - m_lastUploadBytes;
        __int64 downloadDiff = m_totalDownload - m_lastDownloadBytes;
        
        m_uploadSpeed = (uploadDiff * 1000) / elapsed;
        m_downloadSpeed = (downloadDiff * 1000) / elapsed;
        
        m_lastUploadBytes = m_totalUpload;
        m_lastDownloadBytes = m_totalDownload;
        m_lastUpdateTime = currentTime;
    }
}

void TrafficManager::ResetStats() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_totalUpload = 0;
    m_totalDownload = 0;
    m_uploadSpeed = 0;
    m_downloadSpeed = 0;
    m_lastUploadBytes = 0;
    m_lastDownloadBytes = 0;
    m_lastUpdateTime = GetTickCount();
}
