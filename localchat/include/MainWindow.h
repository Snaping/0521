#pragma once
#include "Common.h"
#include "NetworkManager.h"
#include "UserManager.h"
#include "MessageManager.h"
#include "FileTransfer.h"

class MainWindow {
public:
    MainWindow(HINSTANCE hInstance);
    ~MainWindow();

    bool Create();
    void Show(int nCmdShow);
    void RunMessageLoop();

    HWND GetHwnd() const { return m_hwnd; }
    NetworkManager* GetNetworkManager() const { return m_networkManager; }
    UserManager* GetUserManager() const { return m_userManager; }
    MessageManager* GetMessageManager() const { return m_messageManager; }
    FileTransfer* GetFileTransfer() const { return m_fileTransfer; }
    bool IsGroupChat() const { return m_isGroupChat; }
    std::string GetCurrentChatTarget() const { return m_currentChatTarget; }
    void AppendMessagePublic(const ChatMessage& message) { AppendMessage(message); }

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam);

    void CreateControls();
    void LayoutControls();
    void UpdateUserList();
    void UpdateChatArea();
    void AppendMessage(const ChatMessage& message);

    void OnSendMessage();
    void OnSendFile();
    void OnEmoticonClicked(const std::string& shortcut);
    void OnUserSelected(int index);
    void OnGroupChatSelected();

    void InitNetwork();
    void SetupCallbacks();
    void ShowEmoticonPanel();

    HWND m_hwnd;
    HINSTANCE m_hInstance;

    HWND m_hUserList;
    HWND m_hChatArea;
    HWND m_hInputArea;
    HWND m_hSendBtn;
    HWND m_hFileBtn;
    HWND m_hEmoticonBtn;
    HWND m_hGroupChatBtn;
    HWND m_hEmoticonPanel;
    HWND m_hStatusBar;

    NetworkManager* m_networkManager;
    UserManager* m_userManager;
    MessageManager* m_messageManager;
    FileTransfer* m_fileTransfer;

    std::string m_currentChatTarget;
    bool m_isGroupChat;
    std::string m_localUsername;

    static const int ID_USER_LIST = 1001;
    static const int ID_CHAT_AREA = 1002;
    static const int ID_INPUT_AREA = 1003;
    static const int ID_SEND_BTN = 1004;
    static const int ID_FILE_BTN = 1005;
    static const int ID_EMOTICON_BTN = 1006;
    static const int ID_GROUP_CHAT_BTN = 1007;
};
