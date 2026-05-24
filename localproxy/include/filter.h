#ifndef FILTER_H
#define FILTER_H

#include "common.h"

class FilterManager {
public:
    static FilterManager& GetInstance();
    
    void AddToBlacklist(const char* ipOrDomain);
    void RemoveFromBlacklist(const char* ipOrDomain);
    void AddToWhitelist(const char* ipOrDomain);
    void RemoveFromWhitelist(const char* ipOrDomain);
    
    bool IsAllowed(const char* ip, const char* domain);
    
    void SetBlacklistEnabled(bool enabled);
    void SetWhitelistEnabled(bool enabled);
    bool IsBlacklistEnabled() const;
    bool IsWhitelistEnabled() const;
    
    void LoadFromFile(const char* filename);
    void SaveToFile(const char* filename);
    
    const std::vector<std::string>& GetBlacklist() const;
    const std::vector<std::string>& GetWhitelist() const;
    
private:
    FilterManager();
    
    bool MatchPattern(const std::string& pattern, const std::string& value);
    
    std::vector<std::string> m_blacklist;
    std::vector<std::string> m_whitelist;
    bool m_blacklistEnabled;
    bool m_whitelistEnabled;
    std::mutex m_mutex;
};

#endif
