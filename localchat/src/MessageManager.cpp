#include "../include/MessageManager.h"
#include <iomanip>
#include <sstream>
#include <ctime>
#include <fstream>

MessageManager::MessageManager() {
}

MessageManager::~MessageManager() {
}

void MessageManager::AddMessage(const ChatMessage& message) {
    std::lock_guard<std::mutex> lock(m_messageMutex);
    if (message.isGroup) {
        m_groupMessages.push_back(message);
    } else {
        m_privateMessages[message.receiver].push_back(message);
    }
}

std::vector<ChatMessage> MessageManager::GetMessages(const std::string& chatTarget) const {
    std::lock_guard<std::mutex> lock(m_messageMutex);
    auto it = m_privateMessages.find(chatTarget);
    if (it != m_privateMessages.end()) {
        return it->second;
    }
    return std::vector<ChatMessage>();
}

std::vector<ChatMessage> MessageManager::GetGroupMessages() const {
    std::lock_guard<std::mutex> lock(m_messageMutex);
    return m_groupMessages;
}

bool MessageManager::SaveHistory(const std::string& chatTarget, const std::wstring& filePath) {
    std::wofstream file(filePath);
    if (!file.is_open()) return false;

    std::vector<ChatMessage> messages;
    if (chatTarget == "GROUP") {
        messages = GetGroupMessages();
    } else {
        messages = GetMessages(chatTarget);
    }

    for (const auto& msg : messages) {
        file << std::wstring(msg.timestamp.begin(), msg.timestamp.end()) << L"|"
             << std::wstring(msg.sender.begin(), msg.sender.end()) << L"|"
             << std::wstring(msg.content.begin(), msg.content.end()) << L"\n";
    }

    file.close();
    return true;
}

bool MessageManager::LoadHistory(const std::string& chatTarget, const std::wstring& filePath) {
    std::wifstream file(filePath);
    if (!file.is_open()) return false;

    std::wstring line;
    while (std::getline(file, line)) {
        size_t pos1 = line.find(L'|');
        size_t pos2 = line.find(L'|', pos1 + 1);

        if (pos1 != std::wstring::npos && pos2 != std::wstring::npos) {
            ChatMessage msg;
            msg.timestamp = std::string(line.begin(), line.begin() + pos1);
            msg.sender = std::string(line.begin() + pos1 + 1, line.begin() + pos2);
            msg.content = std::string(line.begin() + pos2 + 1, line.end());
            msg.isGroup = (chatTarget == "GROUP");
            msg.receiver = chatTarget;
            msg.type = MSG_TEXT_PRIVATE;

            AddMessage(msg);
        }
    }

    file.close();
    return true;
}

void MessageManager::AddEmoticon(const std::string& shortcut, const std::wstring& imagePath) {
    std::lock_guard<std::mutex> lock(m_messageMutex);
    m_emoticons[shortcut] = imagePath;
}

std::wstring MessageManager::GetEmoticonPath(const std::string& shortcut) const {
    std::lock_guard<std::mutex> lock(m_messageMutex);
    auto it = m_emoticons.find(shortcut);
    if (it != m_emoticons.end()) {
        return it->second;
    }
    return L"";
}

std::vector<std::pair<std::string, std::wstring>> MessageManager::GetAllEmoticons() const {
    std::lock_guard<std::mutex> lock(m_messageMutex);
    std::vector<std::pair<std::string, std::wstring>> emoticons;
    for (const auto& pair : m_emoticons) {
        emoticons.push_back(pair);
    }
    return emoticons;
}

std::string MessageManager::ProcessEmoticons(const std::string& message) const {
    std::string result = message;
    auto emoticons = GetAllEmoticons();
    for (const auto& pair : emoticons) {
        size_t pos = 0;
        while ((pos = result.find(pair.first, pos)) != std::string::npos) {
            result.replace(pos, pair.first.length(), "[EMO:" + pair.first + "]");
            pos += pair.first.length() + 6;
        }
    }
    return result;
}

std::string MessageManager::GetCurrentTimestamp() const {
    std::time_t t = std::time(nullptr);
    std::tm tm = *std::localtime(&t);
    std::stringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}
