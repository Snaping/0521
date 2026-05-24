#pragma once

#include <windows.h>
#include <cstdint>

namespace pmi {

constexpr uint32_t kSharedMagic    = 0x494D504D; // "PMPI"
constexpr uint32_t kSharedVersion  = 0x00020000;
constexpr uint32_t kMaxLog         = 512;
constexpr uint32_t kMaxInjectReq   = 16;
constexpr uint32_t kMaxHostCopyData = 2048;
constexpr uint32_t kMaxApiHooks    = 16;
constexpr uint32_t kMaxAckEntries  = 64;
constexpr uint32_t kInjectMsg      = WM_APP + 0x1337;
constexpr uint32_t kRequestUnloadMsg = WM_APP + 0x1338;
constexpr uint32_t kHostCopyDataMsg  = WM_APP + 0x1339;
constexpr uint32_t kApiHookInstallMsg = WM_APP + 0x1340;
constexpr uint32_t kApiHookRemoveMsg  = WM_APP + 0x1341;
constexpr wchar_t  kSharedMemName[]  = L"Local\\PMI_SharedMemory";
constexpr wchar_t  kDllName[]        = L"HookProvider.dll";

enum class LogKind : uint32_t {
    Info     = 0,
    Sent     = 1,
    Intercept= 2,
    Error    = 3,
    Status   = 4,
    ApiHook  = 5,
    Ack      = 6,
};

struct LogEntry {
    uint64_t  timestamp;
    uint32_t  pid;
    uint32_t  tid;
    LogKind   kind;
    uint32_t  message;
    uintptr_t wparam;
    uintptr_t lparam;
    uintptr_t retval;
    uint32_t  msgId;
    wchar_t   text[128];
};

enum class InjectKind : uint32_t {
    PostMessage   = 0,
    SendMessage   = 1,
    ReplaceNext   = 2,
    SendCopyData  = 3,
};

struct InjectRequest {
    uint32_t    slot;
    uint32_t    targetPid;
    uint32_t    targetTid;
    HWND        targetHwnd;
    InjectKind  kind;
    uint32_t    message;
    WPARAM      wparam;
    LPARAM      lparam;
    uint32_t    dataLen;
    uint8_t     data[1024];
    uint32_t    msgId;
};

enum class ApiHookAction : uint32_t {
    Install  = 0,
    Remove   = 1,
};

enum class ApiHookRedirect : uint32_t {
    None            = 0,
    ReturnZero      = 1,
    ReturnOne       = 2,
    ReturnCustom    = 3,
    ModifyArgs      = 4,
    LogOnly         = 5,
};

struct ApiHookConfig {
    uint32_t        slot;
    uint32_t        targetTid;
    ApiHookAction   action;
    ApiHookRedirect redirect;
    uintptr_t       customReturn;
    uintptr_t       modifyArgMask;
    uintptr_t       modifyArgValues[4];
    wchar_t         moduleName[64];
    char            procName[128];
};

struct ApiHookState {
    uint32_t    slot;
    uint32_t    pid;
    uint32_t    tid;
    uint32_t    installed;
    uint32_t    callCount;
    uintptr_t   originalFunc;
    uintptr_t   hookFunc;
    uintptr_t*  iatEntry;
    wchar_t     moduleName[64];
    char        procName[128];
    uint64_t    installTime;
    uint64_t    lastCallTime;
};

struct MessageAck {
    uint32_t    msgId;
    uint32_t    pid;
    uint32_t    tid;
    HWND        hwnd;
    uint32_t    message;
    WPARAM      wparam;
    LPARAM      lparam;
    LRESULT     result;
    uint32_t    processed;
    uint64_t    sentTime;
    uint64_t    ackTime;
};

struct HookStatus {
    uint32_t    pid;
    uint32_t    tid;
    HWND        hwnd;
    HHOOK       hook;
    uint64_t    loadTime;
    uint64_t    lastActivity;
    uint32_t    messagesHandled;
    uint32_t    injected;
    uint32_t    unloadRequested;
};

struct SharedMemory {
    uint32_t       magic;
    uint32_t       version;
    uint32_t       size;
    HINSTANCE      dllHandle;
    HHOOK          hookHandle;
    HWND           hostWindow;
    uint32_t       hostPid;
    uint32_t       hostTid;
    volatile LONG  logWriteIdx;
    volatile LONG  logReadIdx;
    volatile LONG  injectWriteIdx;
    volatile LONG  injectReadIdx;
    volatile LONG  apiHookWriteIdx;
    volatile LONG  apiHookReadIdx;
    volatile LONG  ackWriteIdx;
    volatile LONG  ackReadIdx;
    volatile LONG  nextMsgId;
    HookStatus     injected[64];
    uint32_t       injectedCount;
    uint32_t       hostCopyDataLen;
    uint8_t        hostCopyData[kMaxHostCopyData];
    LogEntry       log[kMaxLog];
    InjectRequest  injectReq[kMaxInjectReq];
    ApiHookConfig  apiHookReq[kMaxApiHooks];
    ApiHookState   apiHooks[kMaxApiHooks];
    uint32_t       apiHookCount;
    MessageAck     acks[kMaxAckEntries];
};

} // namespace pmi
