#pragma once
#include "Common.h"
#include "HttpClient.h"
#include <thread>
#include <atomic>

class ProxyServer {
public:
    using TransactionCallback = std::function<void(const HttpTransaction&)>;

    ProxyServer();
    ~ProxyServer();

    bool start(uint16_t port = PROXY_PORT);
    void stop();
    bool isRunning() const { return m_running; }
    uint16_t getPort() const { return m_port; }

    void setTransactionCallback(TransactionCallback callback) { m_callback = callback; }
    const std::vector<HttpTransaction>& getTransactions() const { return m_transactions; }
    void clearTransactions();
    size_t getTransactionCount() const { return m_transactions.size(); }
    const HttpTransaction* getTransaction(size_t index) const;
    bool replayTransaction(size_t index);

private:
    SOCKET m_serverSocket;
    uint16_t m_port;
    std::atomic<bool> m_running;
    std::thread m_acceptThread;
    std::vector<std::thread> m_clientThreads;
    std::vector<HttpTransaction> m_transactions;
    mutable std::mutex m_transactionsMutex;
    TransactionCallback m_callback;
    std::atomic<uint64_t> m_transactionId;

    void acceptLoop();
    void handleClient(SOCKET clientSocket);
    void handleHttpConnect(SOCKET clientSocket, const std::string& requestData);
    void handleHttpRequest(SOCKET clientSocket, const std::string& requestData, bool isHttps);
    bool receiveData(SOCKET socket, std::string& data, int timeoutMs = 30000);
    bool sendData(SOCKET socket, const std::string& data);
    uint64_t nextTransactionId() { return ++m_transactionId; }
    void addTransaction(const HttpTransaction& tx);
};
