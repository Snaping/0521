#pragma once
#include "Common.h"
#include "PingTester.h"
#include "SpeedTester.h"

struct TestServer {
    std::wstring name;
    std::wstring host;
    std::wstring downloadUrl;
    std::wstring uploadUrl;
    int pingPort;
};

class NetworkTester {
public:
    NetworkTester();
    ~NetworkTester();

    bool Initialize();
    void Cleanup();
    void Cancel();

    void StartTest(const TestServer& server,
        std::function<void(TestState state, double progress, const SpeedTestResult& result)> callback);

    const std::vector<TestServer>& GetServers() const;
    TestState GetState() const { return state; }

private:
    PingTester pingTester;
    SpeedTester speedTester;
    std::vector<TestServer> servers;
    std::atomic<TestState> state;
    std::thread testThread;
    std::atomic<bool> running;

    void RunTest(const TestServer& server,
        std::function<void(TestState, double, const SpeedTestResult&)> callback);
    
    void InitializeServers();
};
