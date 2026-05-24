#include "../include/FileTransfer.h"
#include <sstream>
#include <random>

FileTransfer::FileTransfer() {
}

FileTransfer::~FileTransfer() {
    for (auto& pair : m_fileStreams) {
        if (pair.second.is_open()) {
            pair.second.close();
        }
    }
    for (auto& pair : m_transferThreads) {
        if (pair.second.joinable()) {
            pair.second.join();
        }
    }
}

void FileTransfer::SetNetworkCallback(std::function<void(const std::string&, const std::string&)> sendFunc) {
    m_sendNetworkMessage = sendFunc;
}

bool FileTransfer::StartSendFile(const std::string& filePath, const std::string& peerIp) {
    std::ifstream file(filePath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return false;

    long long fileSize = file.tellg();
    file.close();

    std::string transferId = GenerateTransferId();
    std::string fileName = filePath.substr(filePath.find_last_of("\\/") + 1);

    FileTransferInfo info;
    info.fileName = fileName;
    info.filePath = filePath;
    info.fileSize = fileSize;
    info.transferred = 0;
    info.peerIp = peerIp;
    info.peerPort = TCP_PORT;
    info.isSender = true;
    info.paused = false;
    info.transferId = transferId;

    {
        std::lock_guard<std::mutex> lock(m_transferMutex);
        m_transfers[transferId] = info;
    }

    std::stringstream ss;
    ss << "FILE_REQUEST|" << transferId << "|" << fileName << "|" << fileSize;
    if (m_sendNetworkMessage) {
        m_sendNetworkMessage(peerIp, ss.str());
    }

    return true;
}

bool FileTransfer::StartReceiveFile(const std::string& fileName, long long fileSize, const std::string& peerIp, const std::string& transferId) {
    FileTransferInfo info;
    info.fileName = fileName;
    info.filePath = "received_" + fileName;
    info.fileSize = fileSize;
    info.transferred = 0;
    info.peerIp = peerIp;
    info.peerPort = TCP_PORT;
    info.isSender = false;
    info.paused = false;
    info.transferId = transferId;

    {
        std::lock_guard<std::mutex> lock(m_transferMutex);
        m_transfers[transferId] = info;
        m_fileStreams[transferId].open(info.filePath, std::ios::binary | std::ios::out);
    }

    return true;
}

void FileTransfer::HandleFileRequest(const std::string& peerIp, const std::string& fileName, long long fileSize, const std::string& transferId) {
    FileTransferInfo info;
    info.fileName = fileName;
    info.fileSize = fileSize;
    info.peerIp = peerIp;
    info.transferId = transferId;
    info.isSender = false;

    if (m_onFileRequest) {
        m_onFileRequest(info);
    }
}

void FileTransfer::HandleFileAccept(const std::string& transferId) {
    auto it = m_transfers.find(transferId);
    if (it != m_transfers.end() && it->second.isSender) {
        m_transferThreads[transferId] = std::thread(&FileTransfer::SendFileThread, this, transferId);
    }
}

void FileTransfer::HandleFileReject(const std::string& transferId) {
    CancelTransfer(transferId);
}

void FileTransfer::HandleFileData(const std::string& transferId, const char* data, int length, long long offset) {
    std::lock_guard<std::mutex> lock(m_transferMutex);
    auto it = m_transfers.find(transferId);
    if (it == m_transfers.end()) return;

    auto streamIt = m_fileStreams.find(transferId);
    if (streamIt == m_fileStreams.end() || !streamIt->second.is_open()) return;

    if (offset != it->second.transferred) {
        streamIt->second.seekp(offset);
    }

    streamIt->second.write(data, length);
    it->second.transferred += length;

    if (m_onTransferProgress) {
        m_onTransferProgress(transferId, it->second.transferred, it->second.fileSize);
    }

    if (it->second.transferred >= it->second.fileSize) {
        streamIt->second.close();
        if (m_onTransferComplete) {
            m_onTransferComplete(transferId);
        }
    }
}

void FileTransfer::HandleFileComplete(const std::string& transferId) {
    std::lock_guard<std::mutex> lock(m_transferMutex);
    auto it = m_transfers.find(transferId);
    if (it != m_transfers.end()) {
        auto streamIt = m_fileStreams.find(transferId);
        if (streamIt != m_fileStreams.end() && streamIt->second.is_open()) {
            streamIt->second.close();
        }

        if (m_onTransferComplete) {
            m_onTransferComplete(transferId);
        }
    }
}

void FileTransfer::HandleFilePause(const std::string& transferId) {
    std::lock_guard<std::mutex> lock(m_transferMutex);
    auto it = m_transfers.find(transferId);
    if (it != m_transfers.end()) {
        it->second.paused = true;
    }
}

void FileTransfer::HandleFileResume(const std::string& transferId) {
    std::lock_guard<std::mutex> lock(m_transferMutex);
    auto it = m_transfers.find(transferId);
    if (it != m_transfers.end()) {
        it->second.paused = false;

        if (!it->second.isSender) {
            std::stringstream ss;
            ss << "FILE_RESUME|" << transferId << "|" << it->second.transferred;
            if (m_sendNetworkMessage) {
                m_sendNetworkMessage(it->second.peerIp, ss.str());
            }
        }
    }
}

void FileTransfer::PauseTransfer(const std::string& transferId) {
    HandleFilePause(transferId);

    auto it = m_transfers.find(transferId);
    if (it != m_transfers.end()) {
        std::string msg = "FILE_PAUSE|" + transferId;
        if (m_sendNetworkMessage) {
            m_sendNetworkMessage(it->second.peerIp, msg);
        }
    }
}

void FileTransfer::ResumeTransfer(const std::string& transferId) {
    HandleFileResume(transferId);

    auto it = m_transfers.find(transferId);
    if (it != m_transfers.end() && it->second.isSender) {
        m_transferThreads[transferId] = std::thread(&FileTransfer::SendFileThread, this, transferId);
    }
}

void FileTransfer::CancelTransfer(const std::string& transferId) {
    std::lock_guard<std::mutex> lock(m_transferMutex);
    auto it = m_transfers.find(transferId);
    if (it != m_transfers.end()) {
        m_transfers.erase(it);
    }

    auto streamIt = m_fileStreams.find(transferId);
    if (streamIt != m_fileStreams.end()) {
        if (streamIt->second.is_open()) {
            streamIt->second.close();
        }
        m_fileStreams.erase(streamIt);
    }
}

std::vector<FileTransferInfo> FileTransfer::GetActiveTransfers() const {
    std::lock_guard<std::mutex> lock(m_transferMutex);
    std::vector<FileTransferInfo> transfers;
    for (const auto& pair : m_transfers) {
        transfers.push_back(pair.second);
    }
    return transfers;
}

FileTransferInfo FileTransfer::GetTransferInfo(const std::string& transferId) const {
    std::lock_guard<std::mutex> lock(m_transferMutex);
    auto it = m_transfers.find(transferId);
    if (it != m_transfers.end()) {
        return it->second;
    }
    return FileTransferInfo();
}

void FileTransfer::SetOnFileRequestCallback(std::function<void(const FileTransferInfo&)> callback) {
    m_onFileRequest = callback;
}

void FileTransfer::SetOnTransferProgressCallback(std::function<void(const std::string&, long long, long long)> callback) {
    m_onTransferProgress = callback;
}

void FileTransfer::SetOnTransferCompleteCallback(std::function<void(const std::string&)> callback) {
    m_onTransferComplete = callback;
}

void FileTransfer::SendFileThread(const std::string& transferId) {
    std::ifstream file;
    long long currentOffset = 0;

    {
        std::lock_guard<std::mutex> lock(m_transferMutex);
        auto it = m_transfers.find(transferId);
        if (it == m_transfers.end()) return;

        file.open(it->second.filePath, std::ios::binary);
        if (!file.is_open()) return;

        currentOffset = it->second.transferred;
        file.seekg(currentOffset);
    }

    const int CHUNK_SIZE = 4096;
    char buffer[CHUNK_SIZE];

    while (true) {
        {
            std::lock_guard<std::mutex> lock(m_transferMutex);
            auto it = m_transfers.find(transferId);
            if (it == m_transfers.end() || it->second.paused) break;
        }

        file.read(buffer, CHUNK_SIZE);
        int bytesRead = file.gcount();

        if (bytesRead <= 0) break;

        std::stringstream ss;
        ss << "FILE_DATA|" << transferId << "|" << currentOffset << "|";
        std::string header = ss.str();

        std::string packet = header + std::string(buffer, bytesRead);

        {
            std::lock_guard<std::mutex> lock(m_transferMutex);
            auto it = m_transfers.find(transferId);
            if (it != m_transfers.end()) {
                if (m_sendNetworkMessage) {
                    m_sendNetworkMessage(it->second.peerIp, packet);
                }
                it->second.transferred += bytesRead;

                if (m_onTransferProgress) {
                    m_onTransferProgress(transferId, it->second.transferred, it->second.fileSize);
                }
            }
        }

        currentOffset += bytesRead;
    }

    file.close();

    {
        std::lock_guard<std::mutex> lock(m_transferMutex);
        auto it = m_transfers.find(transferId);
        if (it != m_transfers.end() && it->second.transferred >= it->second.fileSize) {
            std::string msg = "FILE_COMPLETE|" + transferId;
            if (m_sendNetworkMessage) {
                m_sendNetworkMessage(it->second.peerIp, msg);
            }
            if (m_onTransferComplete) {
                m_onTransferComplete(transferId);
            }
        }
    }
}

std::string FileTransfer::GenerateTransferId() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);

    std::stringstream ss;
    for (int i = 0; i < 16; ++i) {
        ss << std::hex << dis(gen);
    }
    return ss.str();
}
