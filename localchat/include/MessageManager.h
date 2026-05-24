#pragma once
#include "Common.h"

class MessageManager {
public:
    MessageManager();
    ~MessageManager();

    void AddMessage(const ChatMessage& message);
    std::vector<ChatMessage> GetMessages(const std::string& chatTarget) const;
    std::vector<ChatMessage> GetGroupMessages() const;

    bool SaveHistory(const std::string& chatTarget, const std::wstring& filePath);
    bool LoadHistory(const std::string& chatTarget, const std::wstring& filePath);

    void AddEmoticon(const std::string& shortcut, const std::wstring& imagePath);
    std::wstring GetEmoticonPath(const std::string& shortcut) const;
    std::vector<std::pair<std::string, std::wstring>> GetAllEmoticons() const;

    std::string ProcessEmoticons(const std::string& message) const;
    std::string GetCurrentTimestamp() const;

private:
    std::map<std::string, std::vector<ChatMessage>> m_privateMessages;
    std::vector<ChatMessage> m_groupMessages;
    std::map<std::string, std::wstring> m_emoticons;
    mutable std::mutex m_messageMutex;
};
