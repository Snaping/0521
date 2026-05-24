#ifndef AUTH_H
#define AUTH_H

#include "common.h"

class AuthManager {
public:
    static AuthManager& GetInstance();
    
    void SetCredentials(const char* username, const char* password);
    bool ValidateCredentials(const char* username, const char* password);
    bool IsAuthEnabled() const;
    void SetAuthEnabled(bool enabled);
    
private:
    AuthManager();
    
    char m_username[64];
    char m_password[64];
    bool m_authEnabled;
    std::mutex m_mutex;
};

#endif
