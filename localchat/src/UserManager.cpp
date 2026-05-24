#include "../include/UserManager.h"

UserManager::UserManager() {
}

UserManager::~UserManager() {
}

void UserManager::SetLocalUser(const std::string& username, const std::string& ip) {
    m_localUser.username = username;
    m_localUser.ip = ip;
    m_localUser.port = TCP_PORT;
    m_localUser.online = true;
    GetSystemTimeAsFileTime(&m_localUser.lastSeen);
}

UserInfo UserManager::GetLocalUser() const {
    return m_localUser;
}

void UserManager::AddUser(const UserInfo& user) {
    std::lock_guard<std::mutex> lock(m_userMutex);
    m_users[user.username] = user;
}

void UserManager::RemoveUser(const std::string& username) {
    std::lock_guard<std::mutex> lock(m_userMutex);
    auto it = m_users.find(username);
    if (it != m_users.end()) {
        m_users.erase(it);
    }
}

void UserManager::UpdateUserLastSeen(const std::string& username) {
    std::lock_guard<std::mutex> lock(m_userMutex);
    auto it = m_users.find(username);
    if (it != m_users.end()) {
        GetSystemTimeAsFileTime(&it->second.lastSeen);
    }
}

UserInfo UserManager::GetUser(const std::string& username) const {
    std::lock_guard<std::mutex> lock(m_userMutex);
    auto it = m_users.find(username);
    if (it != m_users.end()) {
        return it->second;
    }
    return UserInfo();
}

UserInfo UserManager::GetUserByIp(const std::string& ip) const {
    std::lock_guard<std::mutex> lock(m_userMutex);
    for (const auto& pair : m_users) {
        if (pair.second.ip == ip) {
            return pair.second;
        }
    }
    return UserInfo();
}

std::vector<UserInfo> UserManager::GetOnlineUsers() const {
    std::lock_guard<std::mutex> lock(m_userMutex);
    std::vector<UserInfo> users;
    for (const auto& pair : m_users) {
        if (pair.second.online) {
            users.push_back(pair.second);
        }
    }
    return users;
}

bool UserManager::IsUserOnline(const std::string& username) const {
    std::lock_guard<std::mutex> lock(m_userMutex);
    auto it = m_users.find(username);
    if (it != m_users.end()) {
        return it->second.online;
    }
    return false;
}

void UserManager::CheckOfflineUsers() {
    std::lock_guard<std::mutex> lock(m_userMutex);
    FILETIME currentTime;
    GetSystemTimeAsFileTime(&currentTime);

    for (auto& pair : m_users) {
        ULARGE_INTEGER current, lastSeen;
        current.HighPart = currentTime.dwHighDateTime;
        current.LowPart = currentTime.dwLowDateTime;
        lastSeen.HighPart = pair.second.lastSeen.dwHighDateTime;
        lastSeen.LowPart = pair.second.lastSeen.dwLowDateTime;

        ULONGLONG diff = current.QuadPart - lastSeen.QuadPart;
        ULONGLONG seconds = diff / 10000000;

        if (seconds > 30) {
            pair.second.online = false;
        }
    }
}
