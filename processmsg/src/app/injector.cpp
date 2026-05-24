#include "pmi/app.h"

#include <windows.h>
#include <shlwapi.h>
#include <string>
#include <vector>

#pragma comment(lib, "shlwapi.lib")

namespace pmi {

Injector::Injector(SharedMemoryManager& shm) : shm_(shm) {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    wchar_t* slash = wcsrchr(path, L'\\');
    if (slash) {
        *(slash + 1) = 0;
    }
    dllPath_ = path;
    dllPath_ += kDllName;
}

Injector::~Injector() {
    if (hHook_) {
        UnhookWindowsHookEx(hHook_);
        hHook_ = nullptr;
    }
    if (dllMod_) {
        FreeLibrary(dllMod_);
        dllMod_ = nullptr;
    }
}

bool Injector::EnsureDllLoaded() {
    if (dllMod_) return true;
    dllMod_ = LoadLibraryExW(dllPath_.c_str(), nullptr,
                             LOAD_LIBRARY_SEARCH_DEFAULT_DIRS | LOAD_LIBRARY_SEARCH_USER_DIRS);
    if (!dllMod_) {
        dllMod_ = LoadLibraryW(dllPath_.c_str());
    }
    return dllMod_ != nullptr;
}

bool Injector::Inject(uint32_t targetTid, HWND hwnd) {
    if (!EnsureDllLoaded()) return false;
    if (!shm_.Get()) return false;

    auto InstallFn = (HHOOK(WINAPI*)())GetProcAddress(dllMod_, "InstallGetMsgHook");
    if (!InstallFn) return false;

    HHOOK h = InstallFn();
    if (!h) return false;
    hHook_ = h;

    SharedMemory* shm = shm_.Get();
    shm->hookHandle = h;
    shm->dllHandle = dllMod_;

    PostThreadMessageW(targetTid, kInjectMsg, 0, 0);

    shm_.PushLog(LogKind::Status, GetCurrentProcessId(), GetCurrentThreadId(),
                 0, (WPARAM)targetTid, (LPARAM)hwnd, L"Injected hook into target");
    return true;
}

bool Injector::Uninject(uint32_t targetTid) {
    SharedMemory* shm = shm_.Get();
    if (!shm) return false;

    for (uint32_t i = 0; i < shm->injectedCount; ++i) {
        if (shm->injected[i].tid == targetTid) {
            shm->injected[i].unloadRequested = 1;
            PostThreadMessageW(targetTid, kRequestUnloadMsg, 0, 0);
            shm_.PushLog(LogKind::Status, GetCurrentProcessId(), GetCurrentThreadId(),
                         0, (WPARAM)targetTid, 0, L"Unhook requested");
        }
    }
    return true;
}

bool Injector::IsInjected(uint32_t targetTid) const {
    SharedMemory* shm = shm_.Get();
    if (!shm) return false;
    for (uint32_t i = 0; i < shm->injectedCount; ++i) {
        if (shm->injected[i].tid == targetTid && shm->injected[i].injected) {
            return true;
        }
    }
    return false;
}

uint32_t Injector::AllocateMsgId() {
    SharedMemory* shm = shm_.Get();
    if (!shm) return 0;
    return (uint32_t)InterlockedIncrement(&shm->nextMsgId);
}

bool Injector::SendMessage(uint32_t targetTid, HWND hwnd,
                           uint32_t msg, WPARAM wp, LPARAM lp) {
    InjectRequest req{};
    req.targetTid = targetTid;
    req.targetHwnd = hwnd;
    req.kind = InjectKind::SendMessage;
    req.message = msg;
    req.wparam = wp;
    req.lparam = lp;
    req.msgId = AllocateMsgId();
    if (!shm_.PushInjectRequest(req)) return false;
    PostThreadMessageW(targetTid, kInjectMsg, 0, 0);
    return true;
}

bool Injector::PostMessage(uint32_t targetTid, HWND hwnd,
                           uint32_t msg, WPARAM wp, LPARAM lp) {
    InjectRequest req{};
    req.targetTid = targetTid;
    req.targetHwnd = hwnd;
    req.kind = InjectKind::PostMessage;
    req.message = msg;
    req.wparam = wp;
    req.lparam = lp;
    req.msgId = AllocateMsgId();
    if (!shm_.PushInjectRequest(req)) return false;
    PostThreadMessageW(targetTid, kInjectMsg, 0, 0);
    return true;
}

bool Injector::SendCopyData(uint32_t targetTid, HWND hwnd,
                            uint32_t dataId, const void* data, uint32_t len) {
    InjectRequest req{};
    req.targetTid = targetTid;
    req.targetHwnd = hwnd;
    req.kind = InjectKind::SendCopyData;
    req.wparam = (WPARAM)dataId;
    req.dataLen = len > 1024 ? 1024 : len;
    req.msgId = AllocateMsgId();
    std::memcpy(req.data, data, req.dataLen);
    if (!shm_.PushInjectRequest(req)) return false;
    PostThreadMessageW(targetTid, kInjectMsg, 0, 0);
    return true;
}

bool Injector::RequestUnload(uint32_t targetTid, HWND hwnd) {
    ::PostMessageW(hwnd, kRequestUnloadMsg, 0, 0);
    return Uninject(targetTid);
}

bool Injector::InstallApiHook(uint32_t targetTid, const wchar_t* moduleName,
                               const char* procName, ApiHookRedirect redirect,
                               uintptr_t customReturn) {
    ApiHookConfig cfg{};
    cfg.slot = AllocateMsgId();
    cfg.targetTid = targetTid;
    cfg.action = ApiHookAction::Install;
    cfg.redirect = redirect;
    cfg.customReturn = customReturn;
    wcsncpy_s(cfg.moduleName, moduleName ? moduleName : L"", _TRUNCATE);
    if (procName) {
        strncpy_s(cfg.procName, procName, _TRUNCATE);
    }

    if (!shm_.PushApiHookRequest(cfg)) return false;
    PostThreadMessageW(targetTid, kApiHookInstallMsg, 0, 0);
    return true;
}

bool Injector::RemoveApiHook(uint32_t targetTid, uint32_t slot) {
    ApiHookConfig cfg{};
    cfg.slot = slot;
    cfg.targetTid = targetTid;
    cfg.action = ApiHookAction::Remove;

    if (!shm_.PushApiHookRequest(cfg)) return false;
    PostThreadMessageW(targetTid, kApiHookRemoveMsg, 0, 0);
    return true;
}

std::vector<ApiHookState> Injector::GetApiHookStates() const {
    std::vector<ApiHookState> result;
    SharedMemory* shm = shm_.Get();
    if (!shm) return result;
    for (uint32_t i = 0; i < shm->apiHookCount; ++i) {
        if (shm->apiHooks[i].installed) {
            result.push_back(shm->apiHooks[i]);
        }
    }
    return result;
}

std::vector<MessageAck> Injector::GetPendingAcks() const {
    std::vector<MessageAck> result;
    SharedMemory* shm = shm_.Get();
    if (!shm) return result;
    LONG w = shm->ackWriteIdx;
    LONG r = shm->ackReadIdx;
    while (r < w) {
        MessageAck& ack = shm->acks[r % kMaxAckEntries];
        if (ack.processed) {
            result.push_back(ack);
        }
        ++r;
    }
    shm->ackReadIdx = r;
    return result;
}

const HookStatus* Injector::GetStatus(uint32_t targetTid) const {
    SharedMemory* shm = shm_.Get();
    if (!shm) return nullptr;
    for (uint32_t i = 0; i < shm->injectedCount; ++i) {
        if (shm->injected[i].tid == targetTid) {
            return &shm->injected[i];
        }
    }
    return nullptr;
}

std::vector<HookStatus> Injector::SnapshotStatus() const {
    std::vector<HookStatus> result;
    SharedMemory* shm = shm_.Get();
    if (!shm) return result;
    for (uint32_t i = 0; i < shm->injectedCount; ++i) {
        if (shm->injected[i].injected) {
            result.push_back(shm->injected[i]);
        }
    }
    return result;
}

} // namespace pmi
