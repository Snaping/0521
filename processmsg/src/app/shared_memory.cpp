#include "pmi/app.h"

#include <windows.h>
#include <sddl.h>
#include <cstring>

namespace pmi {

SharedMemoryManager::SharedMemoryManager() = default;

SharedMemoryManager::~SharedMemoryManager() {
    Close();
}

bool SharedMemoryManager::Open(HWND hostWindow) {
    if (ptr_) return true;

    PSECURITY_DESCRIPTOR psd = nullptr;
    ConvertStringSecurityDescriptorToSecurityDescriptorW(
        L"D:(A;;GA;;;WD)(A;;GA;;;SY)(A;;GA;;;BA)",
        SDDL_REVISION_1, &psd, nullptr);

    SECURITY_ATTRIBUTES sa{sizeof(sa), psd, FALSE};

    hMap_ = CreateFileMappingW(INVALID_HANDLE_VALUE, &sa, PAGE_READWRITE,
                               0, sizeof(SharedMemory), kSharedMemName);
    if (!hMap_) {
        LocalFree(psd);
        return false;
    }

    ptr_ = (SharedMemory*)MapViewOfFile(hMap_, FILE_MAP_ALL_ACCESS, 0, 0, 0);
    if (!ptr_) {
        Close();
        LocalFree(psd);
        return false;
    }

    std::memset(ptr_, 0, sizeof(SharedMemory));
    ptr_->magic = kSharedMagic;
    ptr_->version = kSharedVersion;
    ptr_->size = sizeof(SharedMemory);
    ptr_->hostWindow = hostWindow;
    ptr_->hostPid = GetCurrentProcessId();
    ptr_->hostTid = GetCurrentThreadId();
    ptr_->logWriteIdx = 0;
    ptr_->logReadIdx = 0;
    ptr_->injectWriteIdx = 0;
    ptr_->injectReadIdx = 0;
    ptr_->apiHookWriteIdx = 0;
    ptr_->apiHookReadIdx = 0;
    ptr_->ackWriteIdx = 0;
    ptr_->ackReadIdx = 0;
    ptr_->nextMsgId = 0;
    ptr_->injectedCount = 0;
    ptr_->apiHookCount = 0;

    LocalFree(psd);
    return true;
}

void SharedMemoryManager::Close() {
    if (ptr_) {
        UnmapViewOfFile(ptr_);
        ptr_ = nullptr;
    }
    if (hMap_) {
        CloseHandle(hMap_);
        hMap_ = nullptr;
    }
}

bool SharedMemoryManager::PushLog(LogKind kind, uint32_t pid, uint32_t tid,
                                  uint32_t msg, WPARAM wp, LPARAM lp, const wchar_t* text) {
    if (!ptr_) return false;
    LONG idx = InterlockedIncrement(&ptr_->logWriteIdx) - 1;
    LONG slot = idx % kMaxLog;
    LogEntry& e = ptr_->log[slot];
    e.timestamp = (uint64_t)GetTickCount64();
    e.pid = pid;
    e.tid = tid;
    e.kind = kind;
    e.message = msg;
    e.wparam = (uintptr_t)wp;
    e.lparam = (uintptr_t)lp;
    e.retval = 0;
    e.msgId = 0;
    if (text) wcsncpy_s(e.text, text, _TRUNCATE);
    else e.text[0] = 0;
    return true;
}

bool SharedMemoryManager::PushInjectRequest(const InjectRequest& req) {
    if (!ptr_) return false;
    LONG idx = InterlockedIncrement(&ptr_->injectWriteIdx) - 1;
    LONG slot = idx % kMaxInjectReq;
    ptr_->injectReq[slot] = req;
    ptr_->injectReq[slot].slot = slot;
    return true;
}

bool SharedMemoryManager::PushApiHookRequest(const ApiHookConfig& cfg) {
    if (!ptr_) return false;
    LONG idx = InterlockedIncrement(&ptr_->apiHookWriteIdx) - 1;
    LONG slot = idx % kMaxApiHooks;
    ptr_->apiHookReq[slot] = cfg;
    ptr_->apiHookReq[slot].slot = slot;
    return true;
}

} // namespace pmi
