#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <thread>
#include <functional>

#pragma comment(lib, "ws2_32.lib")

#define MULTICAST_GROUP "239.255.0.1"
#define MULTICAST_PORT 6789
#define TCP_PORT 6790
#define MAX_BUFFER 4096
#define MAX_USERNAME 32
#define MAX_MESSAGE 2048

enum MessageType {
    MSG_USER_ONLINE = 1,
    MSG_USER_OFFLINE,
    MSG_TEXT_PRIVATE,
    MSG_TEXT_GROUP,
    MSG_FILE_REQUEST,
    MSG_FILE_ACCEPT,
    MSG_FILE_REJECT,
    MSG_FILE_DATA,
    MSG_FILE_COMPLETE,
    MSG_FILE_PAUSE,
    MSG_FILE_RESUME,
    MSG_HEARTBEAT
};

struct UserInfo {
    std::string username;
    std::string ip;
    int port;
    bool online;
    FILETIME lastSeen;
};

struct ChatMessage {
    std::string sender;
    std::string receiver;
    std::string content;
    std::string timestamp;
    bool isGroup;
    int type;
};

struct FileTransferInfo {
    std::string fileName;
    std::string filePath;
    long long fileSize;
    long long transferred;
    std::string peerIp;
    int peerPort;
    bool isSender;
    bool paused;
    std::string transferId;
};
