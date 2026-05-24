#ifndef LOGGER_H
#define LOGGER_H

#include "common.h"

class Logger {
public:
    static Logger& GetInstance();
    
    void Init(const char* logPath);
    void Log(const char* level, const char* message);
    void Cleanup();
    
private:
    Logger();
    ~Logger();
    
    FILE* m_logFile;
    std::mutex m_mutex;
    bool m_enabled;
};

#define LOG_INFO(msg)  Logger::GetInstance().Log("INFO", msg)
#define LOG_WARN(msg)  Logger::GetInstance().Log("WARN", msg)
#define LOG_ERROR(msg) Logger::GetInstance().Log("ERROR", msg)

#endif
