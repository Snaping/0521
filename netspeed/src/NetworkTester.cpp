#include "NetworkTester.h"

NetworkTester::NetworkTester() : state(TestState::Idle), running(false) {}

NetworkTester::~NetworkTester() {
    Cleanup();
}

bool NetworkTester::Initialize() {
    InitializeServers();
    return pingTester.Initialize() && speedTester.Initialize();
}

void NetworkTester::Cleanup() {
    Cancel();
    if (testThread.joinable()) {
        testThread.join();
    }
    pingTester.Cleanup();
    speedTester.Cleanup();
}

void NetworkTester::Cancel() {
    running = false;
    speedTester.Cancel();
}

void NetworkTester::InitializeServers() {
    servers = {
        { L"Beijing Telecom", L"119.29.29.29", L"http://speed.cloudflare.com/__down?bytes=50000000", L"http://speed.cloudflare.com/__up", 80 },
        { L"Shanghai Unicom", L"114.114.114.114", L"http://speed.cloudflare.com/__down?bytes=50000000", L"http://speed.cloudflare.com/__up", 80 },
        { L"Guangzhou Mobile", L"223.5.5.5", L"http://speed.cloudflare.com/__down?bytes=50000000", L"http://speed.cloudflare.com/__up", 80 },
        { L"Cloudflare", L"1.1.1.1", L"http://speed.cloudflare.com/__down?bytes=50000000", L"http://speed.cloudflare.com/__up", 80 },
        { L"Google DNS", L"8.8.8.8", L"http://speed.cloudflare.com/__down?bytes=50000000", L"http://speed.cloudflare.com/__up", 80 }
    };
}

const std::vector<TestServer>& NetworkTester::GetServers() const {
    return servers;
}

void NetworkTester::StartTest(const TestServer& server,
    std::function<void(TestState state, double progress, const SpeedTestResult& result)> callback) {
    
    if (running) return;

    running = true;
    if (testThread.joinable()) {
        testThread.join();
    }

    testThread = std::thread(&NetworkTester::RunTest, this, server, callback);
}

void NetworkTester::RunTest(const TestServer& server,
    std::function<void(TestState, double, const SpeedTestResult&)> callback) {
    
    SpeedTestResult result = {};
    result.serverName = server.name;
    result.timestamp = std::chrono::system_clock::now();

    state = TestState::Ping;
    if (running) {
        double latency = pingTester.TestICMP(server.host, 3000);
        if (latency < 0) {
            latency = pingTester.TestTCP(server.host, server.pingPort, 3000);
        }
        result.latency = latency > 0 ? latency : 0;
        
        auto [jitter, loss] = pingTester.TestJitterAndLoss(server.host, 10, 100);
        result.jitter = jitter;
        result.packetLoss = loss;

        if (callback) callback(TestState::Ping, 100.0, result);
    }

    state = TestState::Download;
    if (running) {
        result.downloadSpeed = speedTester.TestDownload(server.downloadUrl, 4,
            [&callback, &result](double progress, const std::vector<SpeedPoint>&) {
                if (callback) callback(TestState::Download, progress, result);
            });
    }

    state = TestState::Upload;
    if (running) {
        result.uploadSpeed = speedTester.TestUpload(server.uploadUrl, 10 * 1024 * 1024, 2,
            [&callback, &result](double progress, const std::vector<SpeedPoint>&) {
                if (callback) callback(TestState::Upload, progress, result);
            });
    }

    state = TestState::Complete;
    running = false;

    if (callback) {
        callback(TestState::Complete, 100.0, result);
    }
}
