#pragma once
#include "Common.h"
#include <fstream>

class FileTransfer {
public:
    FileTransfer();
    ~FileTransfer();

    void SetNetworkCallback(std::function<void(const std::string&, const std::string&)> sendFunc);

    bool StartSendFile(const std::string& filePath, const std::string& peerIp);
    bool StartReceiveFile(const std::string& fileName, long long fileSize, const std::string& peerIp, const std::string& transferId);

    void HandleFileRequest(const std::string& peerIp, const std::string& fileName, long long fileSize, const std::string& transferId);
    void HandleFileAccept(const std::string& transferId);
    void HandleFileReject(const std::string& transferId);
    void HandleFileData(const std::string& transferId, const char* data, int length, long long offset);
    void HandleFileComplete(const std::string& transferId);
    void HandleFilePause(const std::string& transferId);
    void HandleFileResume(const std::string& transferId);

    void PauseTransfer(const std::string& transferId);
    void ResumeTransfer(const std::string& transferId);
    void CancelTransfer(const std::string& transferId);

    std::vector<FileTransferInfo> GetActiveTransfers() const;
    FileTransferInfo GetTransferInfo(const std::string& transferId) const;

    void SetOnFileRequestCallback(std::function<void(const FileTransferInfo&)> callback);
    void SetOnTransferProgressCallback(std::function<void(const std::string&, long long, long long)> callback);
    void SetOnTransferCompleteCallback(std::function<void(const std::string&)> callback);

private:
    void SendFileThread(const std::string& transferId);
    std::string GenerateTransferId();

    std::map<std::string, FileTransferInfo> m_transfers;
    std::map<std::string, std::fstream> m_fileStreams;
    std::map<std::string, std::thread> m_transferThreads;
    std::function<void(const std::string&, const std::string&)> m_sendNetworkMessage;
    std::function<void(const FileTransferInfo&)> m_onFileRequest;
    std::function<void(const std::string&, long long, long long)> m_onTransferProgress;
    std::function<void(const std::string&)> m_onTransferComplete;
    mutable std::mutex m_transferMutex;
};
