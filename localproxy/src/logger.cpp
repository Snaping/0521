#include "logger.h"

Logger::Logger() : m_logFile(NULL), m_enabled(false) {
}

Logger::~Logger() {
    Cleanup();
}

Logger& Logger::GetInstance() {
    static Logger instance;
    return instance;
}

void Logger::Init(const char* logPath) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_logFile) {
        fclose(m_logFile);
    }
    m_logFile = fopen(logPath, "a");
    m_enabled = (m_logFile != NULL);
}

void Logger::Log(const char* level, const char* message) {
    if (!m_enabled || !m_logFile) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(m_mutex);
    
    time_t now = time(NULL);
    struct tm tm;
    localtime_s(&tm, &now);
    
    char timeStr[64];
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", &tm);
    
    fprintf(m_logFile, "[%s] [%s] %s\n", timeStr, level, message);
    fflush(m_logFile);
}

void Logger::Cleanup() {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_logFile) {
        fclose(m_logFile);
        m_logFile = NULL;
    }
    m_enabled = false;
}
