#pragma once

#include <windows.h>
#include <string>
#include <vector>
#include <cstdint>
#include <functional>
#include <mutex>
#include <atomic>
#include <memory>

#include "pmi/shared.h"

namespace pmi {

struct ProcessInfo {
    uint32_t pid;
    uint32_t tid;
    HWND     hwnd;
    std::wstring title;
    std::wstring className;
    std::wstring processName;
};

class ProcessEnumerator {
public:
    static std::vector<ProcessInfo> EnumerateTopLevel();
    static std::wstring             GetProcessName(uint32_t pid);
};

class SharedMemoryManager {
public:
    SharedMemoryManager();
    ~SharedMemoryManager();

    bool Open(HWND hostWindow);
    void Close();
    SharedMemory* Get() const { return ptr_; }

    bool PushLog(LogKind kind, uint32_t pid, uint32_t tid,
                 uint32_t msg, WPARAM wp, LPARAM lp, const wchar_t* text = nullptr);
    bool PushInjectRequest(const InjectRequest& req);
    bool PushApiHookRequest(const ApiHookConfig& cfg);

private:
    HANDLE hMap_ = nullptr;
    SharedMemory* ptr_ = nullptr;
};

class Injector {
public:
    explicit Injector(SharedMemoryManager& shm);
    ~Injector();

    bool Inject(uint32_t targetTid, HWND hwnd);
    bool Uninject(uint32_t targetTid);
    bool IsInjected(uint32_t targetTid) const;

    uint32_t AllocateMsgId();

    bool SendMessage(uint32_t targetTid, HWND hwnd,
                     uint32_t msg, WPARAM wp, LPARAM lp);
    bool PostMessage(uint32_t targetTid, HWND hwnd,
                     uint32_t msg, WPARAM wp, LPARAM lp);
    bool SendCopyData(uint32_t targetTid, HWND hwnd,
                      uint32_t dataId, const void* data, uint32_t len);

    bool RequestUnload(uint32_t targetTid, HWND hwnd);

    bool InstallApiHook(uint32_t targetTid, const wchar_t* moduleName,
                         const char* procName, ApiHookRedirect redirect,
                         uintptr_t customReturn = 0);
    bool RemoveApiHook(uint32_t targetTid, uint32_t slot);

    std::vector<ApiHookState> GetApiHookStates() const;
    std::vector<MessageAck> GetPendingAcks() const;

    const HookStatus* GetStatus(uint32_t targetTid) const;
    std::vector<HookStatus> SnapshotStatus() const;

private:
    SharedMemoryManager& shm_;
    HMODULE dllMod_ = nullptr;
    HHOOK   hHook_  = nullptr;
    std::wstring dllPath_;

    bool EnsureDllLoaded();
};

class Monitor {
public:
    using LogCallback = std::function<void(const LogEntry&)>;
    using AckCallback = std::function<void(const MessageAck&)>;

    explicit Monitor(SharedMemoryManager& shm);
    ~Monitor();

    void Start(LogCallback cb, AckCallback ackCb = nullptr);
    void Stop();

private:
    static DWORD WINAPI ThreadProc(LPVOID arg);
    void Run();

    SharedMemoryManager& shm_;
    LogCallback cb_;
    AckCallback ackCb_;
    std::atomic<bool> running_{false};
    HANDLE thread_ = nullptr;
};

class MainWindow {
public:
    MainWindow();
    ~MainWindow();

    int Run(HINSTANCE hInst, int nCmdShow);

private:
    static LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
    bool CreateChildren(HWND hParent);
    void RefreshProcessList();
    void OnInject();
    void OnUninject();
    void OnSendMessage();
    void OnCopyData();
    void OnRequestUnload();
    void OnAutoUnload();
    void OnInstallApiHook();
    void OnRemoveApiHook();
    void OnRefreshAcks();
    void AppendLog(const LogEntry& e);
    void AppendAck(const MessageAck& ack);
    const ProcessInfo* GetSelectedProcess();

    HINSTANCE hInst_ = nullptr;
    HWND hwnd_ = nullptr;
    HWND hList_ = nullptr;
    HWND hEditMsg_ = nullptr;
    HWND hEditWp_ = nullptr;
    HWND hEditLp_ = nullptr;
    HWND hEditData_ = nullptr;
    HWND hLog_ = nullptr;
    HWND hStatus_ = nullptr;
    HWND hBtnInject_ = nullptr;
    HWND hBtnUninject_ = nullptr;
    HWND hBtnSend_ = nullptr;
    HWND hBtnCopy_ = nullptr;
    HWND hBtnUnload_ = nullptr;
    HWND hBtnApiHook_ = nullptr;
    HWND hBtnRemoveHook_ = nullptr;
    HWND hBtnRefreshAcks_ = nullptr;
    HWND hApiHookList_ = nullptr;
    HWND hAckList_ = nullptr;
    HWND hEditModule_ = nullptr;
    HWND hEditProc_ = nullptr;
    HWND hComboRedirect_ = nullptr;
    HWND hEditReturn_ = nullptr;
    HWND hLblMsg_ = nullptr;
    HWND hLblWp_ = nullptr;
    HWND hLblLp_ = nullptr;
    HWND hLblDataId_ = nullptr;
    HWND hLblModuleId_ = nullptr;
    HWND hLblProcId_ = nullptr;
    HWND hLblRedirectId_ = nullptr;
    HWND hLblReturnId_ = nullptr;
    HWND hLblHookListId_ = nullptr;
    HWND hLblAckListId_ = nullptr;
    HWND hLblProcess_ = nullptr;
    HWND hLblMsgSection_ = nullptr;
    HWND hLblHookSection_ = nullptr;

    std::unique_ptr<SharedMemoryManager> shm_;
    std::unique_ptr<Injector> injector_;
    std::unique_ptr<Monitor> monitor_;
    std::vector<ProcessInfo> processes_;
    std::vector<ApiHookState> apiHooks_;
    std::mutex logMtx_;
    std::mutex ackMtx_;
};

} // namespace pmi
