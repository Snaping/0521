#include "auth.h"

AuthManager::AuthManager() : m_authEnabled(false) {
    strcpy_s(m_username, "admin");
    strcpy_s(m_password, "123456");
}

AuthManager& AuthManager::GetInstance() {
    static AuthManager instance;
    return instance;
}

void AuthManager::SetCredentials(const char* username, const char* password) {
    std::lock_guard<std::mutex> lock(m_mutex);
    strcpy_s(m_username, username);
    strcpy_s(m_password, password);
}

bool AuthManager::ValidateCredentials(const char* username, const char* password) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_authEnabled) {
        return true;
    }
    return (strcmp(username, m_username) == 0 && strcmp(password, m_password) == 0);
}

bool AuthManager::IsAuthEnabled() const {
    return m_authEnabled;
}

void AuthManager::SetAuthEnabled(bool enabled) {
    m_authEnabled = enabled;
}
