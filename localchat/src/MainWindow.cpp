#include "../include/MainWindow.h"
#include <sstream>
#include <commctrl.h>
#include <commdlg.h>

#define IDC_EDIT_INPUT 10001
#define IDC_BUTTON_SEND 10002
#define IDC_BUTTON_FILE 10003
#define IDC_BUTTON_EMOJI 10004
#define IDC_BUTTON_GROUP 10005
#define IDC_LIST_USERS 10006
#define IDC_RICH_CHAT 10007

static void HandleFileRequestCallback(MainWindow* window, const std::string& ip, const std::string& rest);
static void HandleMessageReceived(MainWindow* window, const std::string& ip, const std::string& message);

MainWindow::MainWindow(HINSTANCE hInstance)
    : m_hwnd(NULL)
    , m_hInstance(hInstance)
    , m_hUserList(NULL)
    , m_hChatArea(NULL)
    , m_hInputArea(NULL)
    , m_hSendBtn(NULL)
    , m_hFileBtn(NULL)
    , m_hEmoticonBtn(NULL)
    , m_hGroupChatBtn(NULL)
    , m_hEmoticonPanel(NULL)
    , m_hStatusBar(NULL)
    , m_networkManager(new NetworkManager())
    , m_userManager(new UserManager())
    , m_messageManager(new MessageManager())
    , m_fileTransfer(new FileTransfer())
    , m_currentChatTarget("")
    , m_isGroupChat(true)
    , m_localUsername("User") {
}

MainWindow::~MainWindow() {
    m_networkManager->SendMulticastOffline(m_localUsername);
    m_networkManager->Shutdown();

    delete m_networkManager;
    delete m_userManager;
    delete m_messageManager;
    delete m_fileTransfer;
}

bool MainWindow::Create() {
    WNDCLASS wc = {0};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = m_hInstance;
    wc.lpszClassName = L"LanChatWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);

    if (!RegisterClass(&wc)) {
        return false;
    }

    m_hwnd = CreateWindowEx(
        0,
        L"LanChatWindow",
        L"LAN Chat",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 900, 650,
        NULL, NULL, m_hInstance, this
    );

    return (m_hwnd != NULL);
}

void MainWindow::Show(int nCmdShow) {
    ShowWindow(m_hwnd, nCmdShow);
    UpdateWindow(m_hwnd);
}

void MainWindow::RunMessageLoop() {
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

LRESULT CALLBACK MainWindow::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    MainWindow* pThis = NULL;

    if (uMsg == WM_NCCREATE) {
        CREATESTRUCT* pCreate = (CREATESTRUCT*)lParam;
        pThis = (MainWindow*)pCreate->lpCreateParams;
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)pThis);
        pThis->m_hwnd = hwnd;
    } else {
        pThis = (MainWindow*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    }

    if (pThis) {
        return pThis->HandleMessage(uMsg, wParam, lParam);
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

LRESULT MainWindow::HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE:
            CreateControls();
            InitNetwork();
            SetupCallbacks();
            return 0;

        case WM_SIZE:
            LayoutControls();
            return 0;

        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case IDC_BUTTON_SEND:
                    OnSendMessage();
                    break;
                case IDC_BUTTON_FILE:
                    OnSendFile();
                    break;
                case IDC_BUTTON_EMOJI:
                    ShowEmoticonPanel();
                    break;
                case IDC_BUTTON_GROUP:
                    OnGroupChatSelected();
                    break;
                case IDC_LIST_USERS:
                    if (HIWORD(wParam) == LBN_SELCHANGE) {
                        int sel = SendMessage(m_hUserList, LB_GETCURSEL, 0, 0);
                        OnUserSelected(sel);
                    }
                    break;
            }
            return 0;

        case WM_CLOSE:
            DestroyWindow(m_hwnd);
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;

        default:
            return DefWindowProc(m_hwnd, uMsg, wParam, lParam);
    }
}

void MainWindow::CreateControls() {
    m_hUserList = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        L"LISTBOX",
        L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
        0, 0, 200, 500,
        m_hwnd, (HMENU)IDC_LIST_USERS, m_hInstance, NULL
    );

    m_hGroupChatBtn = CreateWindow(
        L"BUTTON",
        L"Group",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 100, 30,
        m_hwnd, (HMENU)IDC_BUTTON_GROUP, m_hInstance, NULL
    );

    m_hChatArea = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        0, 0, 400, 300,
        m_hwnd, (HMENU)IDC_RICH_CHAT, m_hInstance, NULL
    );

    m_hInputArea = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL,
        0, 0, 400, 100,
        m_hwnd, (HMENU)IDC_EDIT_INPUT, m_hInstance, NULL
    );

    m_hEmoticonBtn = CreateWindow(
        L"BUTTON",
        L"Emoji",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 60, 30,
        m_hwnd, (HMENU)IDC_BUTTON_EMOJI, m_hInstance, NULL
    );

    m_hFileBtn = CreateWindow(
        L"BUTTON",
        L"File",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 60, 30,
        m_hwnd, (HMENU)IDC_BUTTON_FILE, m_hInstance, NULL
    );

    m_hSendBtn = CreateWindow(
        L"BUTTON",
        L"Send",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 80, 30,
        m_hwnd, (HMENU)IDC_BUTTON_SEND, m_hInstance, NULL
    );

    m_hStatusBar = CreateWindow(
        STATUSCLASSNAME,
        L"",
        WS_CHILD | WS_VISIBLE,
        0, 0, 0, 0,
        m_hwnd, NULL, m_hInstance, NULL
    );

    HFONT hFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Arial");
    SendMessage(m_hUserList, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(m_hChatArea, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(m_hInputArea, WM_SETFONT, (WPARAM)hFont, TRUE);

    LayoutControls();
}

void MainWindow::LayoutControls() {
    RECT rcClient;
    GetClientRect(m_hwnd, &rcClient);

    int leftWidth = 200;
    int rightWidth = rcClient.right - leftWidth;
    int topHeight = 40;
    int bottomHeight = 150;
    int statusHeight = 25;

    SetWindowPos(m_hUserList, NULL, 0, topHeight, leftWidth, rcClient.bottom - topHeight - statusHeight, SWP_NOZORDER);
    SetWindowPos(m_hGroupChatBtn, NULL, 10, 5, 80, 30, SWP_NOZORDER);

    int chatTop = topHeight;
    int chatHeight = rcClient.bottom - topHeight - bottomHeight - statusHeight;
    SetWindowPos(m_hChatArea, NULL, leftWidth, chatTop, rightWidth, chatHeight, SWP_NOZORDER);

    int inputTop = chatTop + chatHeight;
    int inputHeight = bottomHeight - 40;
    SetWindowPos(m_hInputArea, NULL, leftWidth, inputTop, rightWidth, inputHeight, SWP_NOZORDER);

    int btnTop = inputTop + inputHeight + 5;
    SetWindowPos(m_hEmoticonBtn, NULL, leftWidth + 10, btnTop, 60, 30, SWP_NOZORDER);
    SetWindowPos(m_hFileBtn, NULL, leftWidth + 80, btnTop, 60, 30, SWP_NOZORDER);
    SetWindowPos(m_hSendBtn, NULL, rcClient.right - 100, btnTop, 80, 30, SWP_NOZORDER);

    SetWindowPos(m_hStatusBar, NULL, 0, rcClient.bottom - statusHeight, rcClient.right, statusHeight, SWP_NOZORDER);

    int parts[] = {leftWidth, rcClient.right};
    SendMessage(m_hStatusBar, SB_SETPARTS, 2, (LPARAM)parts);
}

void MainWindow::UpdateUserList() {
    SendMessage(m_hUserList, LB_RESETCONTENT, 0, 0);

    std::vector<UserInfo> users = m_userManager->GetOnlineUsers();
    for (size_t i = 0; i < users.size(); i++) {
        if (users[i].username != m_localUsername) {
            std::wstring wtext(users[i].username.begin(), users[i].username.end());
            SendMessage(m_hUserList, LB_ADDSTRING, 0, (LPARAM)wtext.c_str());
        }
    }

    std::wstring status = L"Online: " + std::to_wstring(users.size());
    SendMessage(m_hStatusBar, SB_SETTEXT, 0, (LPARAM)status.c_str());
}

void MainWindow::UpdateChatArea() {
    SetWindowText(m_hChatArea, L"");

    std::vector<ChatMessage> messages;
    if (m_isGroupChat) {
        messages = m_messageManager->GetGroupMessages();
    } else {
        messages = m_messageManager->GetMessages(m_currentChatTarget);
    }

    for (size_t i = 0; i < messages.size(); i++) {
        AppendMessage(messages[i]);
    }
}

void MainWindow::AppendMessage(const ChatMessage& message) {
    std::wstring displayText;

    if (!message.timestamp.empty()) {
        displayText += L"[";
        displayText += std::wstring(message.timestamp.begin(), message.timestamp.end());
        displayText += L"] ";
    }

    if (message.sender == m_localUsername) {
        displayText += L"Me";
    } else {
        displayText += std::wstring(message.sender.begin(), message.sender.end());
    }
    displayText += L":\r\n";

    displayText += std::wstring(message.content.begin(), message.content.end());
    displayText += L"\r\n\r\n";

    int len = GetWindowTextLength(m_hChatArea);
    SendMessage(m_hChatArea, EM_SETSEL, len, len);
    SendMessage(m_hChatArea, EM_REPLACESEL, FALSE, (LPARAM)displayText.c_str());
    SendMessage(m_hChatArea, EM_SCROLLCARET, 0, 0);
}

void MainWindow::OnSendMessage() {
    int len = GetWindowTextLength(m_hInputArea);
    if (len == 0) return;

    wchar_t* buffer = new wchar_t[len + 1];
    GetWindowText(m_hInputArea, buffer, len + 1);
    std::wstring wtext(buffer);
    delete[] buffer;

    std::string text(wtext.begin(), wtext.end());
    text = m_messageManager->ProcessEmoticons(text);

    ChatMessage msg;
    msg.sender = m_localUsername;
    msg.content = text;
    msg.timestamp = m_messageManager->GetCurrentTimestamp();
    msg.isGroup = m_isGroupChat;
    msg.type = m_isGroupChat ? MSG_TEXT_GROUP : MSG_TEXT_PRIVATE;

    if (m_isGroupChat) {
        msg.receiver = "GROUP";
        m_messageManager->AddMessage(msg);
        AppendMessage(msg);

        std::string packet = "GROUP_MSG|" + m_localUsername + "|" + text;
        std::vector<UserInfo> users = m_userManager->GetOnlineUsers();
        for (size_t i = 0; i < users.size(); i++) {
            if (users[i].username != m_localUsername) {
                if (m_networkManager->ConnectToPeer(users[i].ip, users[i].port)) {
                    m_networkManager->SendTcpMessage(users[i].ip, packet);
                }
            }
        }
    } else {
        msg.receiver = m_currentChatTarget;
        m_messageManager->AddMessage(msg);
        AppendMessage(msg);

        UserInfo user = m_userManager->GetUser(m_currentChatTarget);
        if (!user.ip.empty()) {
            if (m_networkManager->ConnectToPeer(user.ip, user.port)) {
                std::string packet = "PRIVATE_MSG|" + m_localUsername + "|" + text;
                m_networkManager->SendTcpMessage(user.ip, packet);
            }
        }
    }

    SetWindowText(m_hInputArea, L"");
}

void MainWindow::OnSendFile() {
    if (m_isGroupChat) {
        MessageBox(m_hwnd, L"Please select a user for file transfer", L"Info", MB_OK | MB_ICONINFORMATION);
        return;
    }

    OPENFILENAME ofn = {0};
    wchar_t szFile[MAX_PATH] = {0};

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = m_hwnd;
    ofn.lpstrFilter = L"All Files (*.*)\0*.*\0";
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST;

    if (GetOpenFileName(&ofn)) {
        std::wstring wpath(szFile);
        std::string path(wpath.begin(), wpath.end());

        UserInfo user = m_userManager->GetUser(m_currentChatTarget);
        if (!user.ip.empty()) {
            if (m_networkManager->ConnectToPeer(user.ip, user.port)) {
                m_fileTransfer->StartSendFile(path, user.ip);
            }
        }
    }
}

void MainWindow::OnEmoticonClicked(const std::string& shortcut) {
    std::wstring wshortcut(shortcut.begin(), shortcut.end());
    int len = GetWindowTextLength(m_hInputArea);
    SendMessage(m_hInputArea, EM_SETSEL, len, len);
    SendMessage(m_hInputArea, EM_REPLACESEL, FALSE, (LPARAM)wshortcut.c_str());
}

void MainWindow::OnUserSelected(int index) {
    if (index == LB_ERR) return;

    wchar_t buffer[256];
    SendMessage(m_hUserList, LB_GETTEXT, index, (LPARAM)buffer);
    std::wstring wtext(buffer);
    m_currentChatTarget = std::string(wtext.begin(), wtext.end());
    m_isGroupChat = false;

    UpdateChatArea();

    std::wstring status = L"Chatting with " + wtext;
    SendMessage(m_hStatusBar, SB_SETTEXT, 1, (LPARAM)status.c_str());
}

void MainWindow::OnGroupChatSelected() {
    m_isGroupChat = true;
    m_currentChatTarget = "";
    UpdateChatArea();
    SendMessage(m_hStatusBar, SB_SETTEXT, 1, (LPARAM)L"Group Chat");
}

void MainWindow::InitNetwork() {
    char hostname[256];
    gethostname(hostname, sizeof(hostname));
    m_localUsername = hostname;

    char ip[16];
    hostent* host = gethostbyname(hostname);
    if (host) {
        inet_ntop(AF_INET, host->h_addr_list[0], ip, sizeof(ip));
        m_userManager->SetLocalUser(m_localUsername, ip);
    }

    m_networkManager->Initialize();
    m_networkManager->StartMulticastListener();
    m_networkManager->StartTcpServer();

    m_networkManager->SendMulticastOnline(m_localUsername);

    m_messageManager->AddEmoticon(":)", L"");
    m_messageManager->AddEmoticon(":(", L"");
    m_messageManager->AddEmoticon(":D", L"");
    m_messageManager->AddEmoticon(":P", L"");
    m_messageManager->AddEmoticon(";)", L"");
    m_messageManager->AddEmoticon(":O", L"");

    OnGroupChatSelected();
}

static void HandleFileRequestCallback(MainWindow* window, const std::string& ip, const std::string& rest) {
    size_t p1 = rest.find('|');
    size_t p2 = rest.find('|', p1 + 1);
    if (p1 == std::string::npos || p2 == std::string::npos) return;
    
    std::string transferId = rest.substr(0, p1);
    std::string fileName = rest.substr(p1 + 1, p2 - p1 - 1);
    std::string sizeStr = rest.substr(p2 + 1);
    long long fileSize = 0;
    std::stringstream ss(sizeStr);
    ss >> fileSize;

    UserInfo user = window->GetUserManager()->GetUserByIp(ip);
    std::wstring wFileName(fileName.begin(), fileName.end());
    std::wstring wUser(user.username.begin(), user.username.end());

    std::wstring prompt = wUser + L" wants to send file: " + wFileName + L"\nAccept?";
    if (MessageBox(window->GetHwnd(), prompt.c_str(), L"File Transfer Request", MB_YESNO | MB_ICONQUESTION) == IDYES) {
        window->GetFileTransfer()->StartReceiveFile(fileName, fileSize, ip, transferId);
        std::string response = "FILE_ACCEPT|" + transferId;
        window->GetNetworkManager()->SendTcpMessage(ip, response);
    } else {
        std::string response = "FILE_REJECT|" + transferId;
        window->GetNetworkManager()->SendTcpMessage(ip, response);
    }
}

static void HandleMessageReceived(MainWindow* window, const std::string& ip, const std::string& message) {
    size_t pos = message.find('|');
    if (pos == std::string::npos) return;
    
    std::string type = message.substr(0, pos);
    std::string rest = message.substr(pos + 1);

    if (type == "GROUP_MSG" || type == "PRIVATE_MSG") {
        size_t pos2 = rest.find('|');
        if (pos2 == std::string::npos) return;
        
        std::string sender = rest.substr(0, pos2);
        std::string content = rest.substr(pos2 + 1);

        ChatMessage msg;
        msg.sender = sender;
        msg.content = content;
        msg.timestamp = window->GetMessageManager()->GetCurrentTimestamp();
        msg.isGroup = (type == "GROUP_MSG");
        msg.receiver = msg.isGroup ? "GROUP" : sender;
        msg.type = msg.isGroup ? MSG_TEXT_GROUP : MSG_TEXT_PRIVATE;

        window->GetMessageManager()->AddMessage(msg);

        if ((msg.isGroup && window->IsGroupChat()) || (!msg.isGroup && !window->IsGroupChat() && window->GetCurrentChatTarget() == sender)) {
            window->AppendMessagePublic(msg);
        }
    }
    else if (type == "FILE_REQUEST") {
        HandleFileRequestCallback(window, ip, rest);
    }
    else if (type == "FILE_ACCEPT") {
        window->GetFileTransfer()->HandleFileAccept(rest);
    }
    else if (type == "FILE_REJECT") {
        window->GetFileTransfer()->HandleFileReject(rest);
        MessageBox(window->GetHwnd(), L"File transfer rejected", L"Info", MB_OK | MB_ICONINFORMATION);
    }
    else if (type == "FILE_DATA") {
        size_t p1 = rest.find('|');
        size_t p2 = rest.find('|', p1 + 1);
        size_t p3 = rest.find('|', p2 + 1);
        if (p1 == std::string::npos || p2 == std::string::npos || p3 == std::string::npos) return;
        
        std::string transferId = rest.substr(0, p1);
        std::string offsetStr = rest.substr(p1 + 1, p2 - p1 - 1);
        long long offset = 0;
        std::stringstream ss(offsetStr);
        ss >> offset;
        
        std::string data = rest.substr(p3);
        window->GetFileTransfer()->HandleFileData(transferId, data.c_str(), (int)data.length(), offset);
    }
    else if (type == "FILE_COMPLETE") {
        window->GetFileTransfer()->HandleFileComplete(rest);
        MessageBox(window->GetHwnd(), L"File transfer complete!", L"Info", MB_OK | MB_ICONINFORMATION);
    }
    else if (type == "FILE_PAUSE") {
        window->GetFileTransfer()->HandleFilePause(rest);
    }
    else if (type == "FILE_RESUME") {
        size_t p1 = rest.find('|');
        if (p1 != std::string::npos) {
            std::string transferId = rest.substr(0, p1);
            window->GetFileTransfer()->HandleFileResume(transferId);
        }
    }
}

void MainWindow::SetupCallbacks() {
    m_networkManager->SetOnUserOnline([this](const UserInfo& user) {
        if (user.username != m_localUsername) {
            m_userManager->AddUser(user);
            m_networkManager->ConnectToPeer(user.ip, user.port);
            UpdateUserList();
        }
    });

    m_networkManager->SetOnUserOffline([this](const std::string& username) {
        m_userManager->RemoveUser(username);
        UpdateUserList();
    });

    MainWindow* window = this;
    m_networkManager->SetOnMessageReceived([window](const std::string& ip, const std::string& message) {
        HandleMessageReceived(window, ip, message);
    });

    m_fileTransfer->SetNetworkCallback([this](const std::string& ip, const std::string& message) {
        m_networkManager->SendTcpMessage(ip, message);
    });

    m_fileTransfer->SetOnTransferProgressCallback([this](const std::string& transferId, long long transferred, long long total) {
        int percent = (int)((transferred * 100) / total);
        std::wstring status = L"Transfer: " + std::to_wstring(percent) + L"%";
        SendMessage(m_hStatusBar, SB_SETTEXT, 1, (LPARAM)status.c_str());
    });
}

void MainWindow::ShowEmoticonPanel() {
    MessageBox(m_hwnd, L"Supported emoticons:\n\n:) Smile\n:( Sad\n:D Laugh\n:P Tongue\n;) Wink\n:O Surprise", L"Emoticons", MB_OK | MB_ICONINFORMATION);
}
