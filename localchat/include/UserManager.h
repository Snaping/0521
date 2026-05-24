#pragma once
#include "Common.h"

class UserManager {
public:
    UserManager();
    ~UserManager();

    void SetLocalUser(const std::string& username, const std::string& ip);
    UserInfo GetLocalUser() const;

    void AddUser(const UserInfo& user);
    void RemoveUser(const std::string& username);
    void UpdateUserLastSeen(const std::string& username);

    UserInfo GetUser(const std::string& username) const;
    UserInfo GetUserByIp(const std::string& ip) const;
    std::vector<UserInfo> GetOnlineUsers() const;

    bool IsUserOnline(const std::string& username) const;
    void CheckOfflineUsers();

private:
    UserInfo m_localUser;
    std::map<std::string, UserInfo> m_users;
    mutable std::mutex m_userMutex;
};
