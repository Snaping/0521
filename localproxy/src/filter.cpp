#include "filter.h"
#include <fstream>
#include <algorithm>

FilterManager::FilterManager() : m_blacklistEnabled(false), m_whitelistEnabled(false) {
}

FilterManager& FilterManager::GetInstance() {
    static FilterManager instance;
    return instance;
}

void FilterManager::AddToBlacklist(const char* ipOrDomain) {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::string item(ipOrDomain);
    if (std::find(m_blacklist.begin(), m_blacklist.end(), item) == m_blacklist.end()) {
        m_blacklist.push_back(item);
    }
}

void FilterManager::RemoveFromBlacklist(const char* ipOrDomain) {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::string item(ipOrDomain);
    m_blacklist.erase(std::remove(m_blacklist.begin(), m_blacklist.end(), item), m_blacklist.end());
}

void FilterManager::AddToWhitelist(const char* ipOrDomain) {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::string item(ipOrDomain);
    if (std::find(m_whitelist.begin(), m_whitelist.end(), item) == m_whitelist.end()) {
        m_whitelist.push_back(item);
    }
}

void FilterManager::RemoveFromWhitelist(const char* ipOrDomain) {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::string item(ipOrDomain);
    m_whitelist.erase(std::remove(m_whitelist.begin(), m_whitelist.end(), item), m_whitelist.end());
}

bool FilterManager::MatchPattern(const std::string& pattern, const std::string& value) {
    if (pattern.find('*') == std::string::npos) {
        return pattern == value;
    }
    
    size_t pos = pattern.find('*');
    std::string prefix = pattern.substr(0, pos);
    std::string suffix = pattern.substr(pos + 1);
    
    if (value.length() < prefix.length() + suffix.length()) {
        return false;
    }
    
    if (value.substr(0, prefix.length()) != prefix) {
        return false;
    }
    
    if (value.substr(value.length() - suffix.length()) != suffix) {
        return false;
    }
    
    return true;
}

bool FilterManager::IsAllowed(const char* ip, const char* domain) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::string ipStr(ip ? ip : "");
    std::string domainStr(domain ? domain : "");
    
    if (m_whitelistEnabled) {
        bool inWhitelist = false;
        for (const auto& item : m_whitelist) {
            if (MatchPattern(item, ipStr) || MatchPattern(item, domainStr)) {
                inWhitelist = true;
                break;
            }
        }
        if (!inWhitelist) {
            return false;
        }
    }
    
    if (m_blacklistEnabled) {
        for (const auto& item : m_blacklist) {
            if (MatchPattern(item, ipStr) || MatchPattern(item, domainStr)) {
                return false;
            }
        }
    }
    
    return true;
}

void FilterManager::SetBlacklistEnabled(bool enabled) {
    m_blacklistEnabled = enabled;
}

void FilterManager::SetWhitelistEnabled(bool enabled) {
    m_whitelistEnabled = enabled;
}

bool FilterManager::IsBlacklistEnabled() const {
    return m_blacklistEnabled;
}

bool FilterManager::IsWhitelistEnabled() const {
    return m_whitelistEnabled;
}

void FilterManager::LoadFromFile(const char* filename) {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::ifstream file(filename);
    if (!file.is_open()) {
        return;
    }
    
    std::string line;
    bool isBlacklist = true;
    
    while (std::getline(file, line)) {
        if (line == "[BLACKLIST]") {
            isBlacklist = true;
            continue;
        } else if (line == "[WHITELIST]") {
            isBlacklist = false;
            continue;
        }
        
        if (line.empty() || line[0] == '#') {
            continue;
        }
        
        if (isBlacklist) {
            m_blacklist.push_back(line);
        } else {
            m_whitelist.push_back(line);
        }
    }
    
    file.close();
}

void FilterManager::SaveToFile(const char* filename) {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::ofstream file(filename);
    if (!file.is_open()) {
        return;
    }
    
    file << "[BLACKLIST]\n";
    for (const auto& item : m_blacklist) {
        file << item << "\n";
    }
    
    file << "\n[WHITELIST]\n";
    for (const auto& item : m_whitelist) {
        file << item << "\n";
    }
    
    file.close();
}

const std::vector<std::string>& FilterManager::GetBlacklist() const {
    return m_blacklist;
}

const std::vector<std::string>& FilterManager::GetWhitelist() const {
    return m_whitelist;
}
