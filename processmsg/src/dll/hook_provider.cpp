#include <windows.h>
#include <cstdint>
#include <atomic>
#include <string>
#include <cstring>

#include "pmi/shared.h"

using namespace pmi;

namespace {

struct IatHookContext {
    uint32_t        slot;
    ApiHookConfig   config;
    ApiHookState    state;
    uintptr_t*      iatEntry;
    uintptr_t       originalFunc;
    uint8_t         trampoline[64];
    uint32_t        trampolineSize;
    bool            installed;
};

struct DllContext {
    HINSTANCE      hModule = nullptr;
    HANDLE         hMap    = nullptr;
    SharedMemory*  shared  = nullptr;
    HHOOK          hHook   = nullptr;
    std::atomic<uint32_t> messagesHandled{0};
    uint32_t       myTid   = 0;
    uint32_t       myPid   = 0;
    HWND           myHwnd  = nullptr;
    bool           registered = false;

    uint32_t       replaceTargetTid = 0;
    InjectRequest  replaceReq{};
    bool           replacePending   = false;

    IatHookContext iatHooks[kMaxApiHooks];
    uint32_t       iatHookCount = 0;
};

DllContext g_ctx{};

uint64_t NowMs() {
    FILETIME ft{};
    GetSystemTimeAsFileTime(&ft);
    ULARGE_INTEGER ui{};
    ui.LowPart = ft.dwLowDateTime;
    ui.HighPart = ft.dwHighDateTime;
    return (uint64_t)(ui.QuadPart / 10000ULL - 11644473600000ULL);
}

void WriteLog(LogKind kind, uint32_t msg, WPARAM wp, LPARAM lp,
              const wchar_t* text = nullptr, uintptr_t retval = 0, uint32_t msgId = 0) {
    if (!g_ctx.shared) return;
    LONG idx = InterlockedIncrement(&g_ctx.shared->logWriteIdx) - 1;
    LONG slot = idx % kMaxLog;
    LogEntry& e = g_ctx.shared->log[slot];
    e.timestamp = NowMs();
    e.pid = g_ctx.myPid;
    e.tid = g_ctx.myTid;
    e.kind = kind;
    e.message = msg;
    e.wparam = (uintptr_t)wp;
    e.lparam = (uintptr_t)lp;
    e.retval = retval;
    e.msgId = msgId;
    if (text) {
        wcsncpy_s(e.text, text, _TRUNCATE);
    } else {
        e.text[0] = 0;
    }
}

bool AttachToShared() {
    if (g_ctx.hMap) return true;
    g_ctx.hMap = OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, kSharedMemName);
    if (!g_ctx.hMap) return false;
    g_ctx.shared = (SharedMemory*)MapViewOfFile(g_ctx.hMap, FILE_MAP_ALL_ACCESS, 0, 0, 0);
    return g_ctx.shared != nullptr;
}

void DetachShared() {
    if (g_ctx.shared) {
        UnmapViewOfFile(g_ctx.shared);
        g_ctx.shared = nullptr;
    }
    if (g_ctx.hMap) {
        CloseHandle(g_ctx.hMap);
        g_ctx.hMap = nullptr;
    }
}

void RegisterInjected() {
    if (!g_ctx.shared) return;
    for (uint32_t i = 0; i < 64; ++i) {
        if (g_ctx.shared->injected[i].pid == g_ctx.myPid &&
            g_ctx.shared->injected[i].tid == g_ctx.myTid) {
            g_ctx.shared->injected[i].hook = g_ctx.hHook;
            g_ctx.shared->injected[i].loadTime = NowMs();
            g_ctx.shared->injected[i].injected = 1;
            g_ctx.shared->injected[i].unloadRequested = 0;
            return;
        }
    }
    uint32_t idx = g_ctx.shared->injectedCount;
    if (idx < 64) {
        HookStatus& s = g_ctx.shared->injected[idx];
        s.pid = g_ctx.myPid;
        s.tid = g_ctx.myTid;
        s.hwnd = g_ctx.myHwnd;
        s.hook = g_ctx.hHook;
        s.loadTime = NowMs();
        s.lastActivity = NowMs();
        s.injected = 1;
        s.unloadRequested = 0;
        g_ctx.shared->injectedCount = idx + 1;
    }
}

void UnregisterInjected() {
    if (!g_ctx.shared) return;
    for (uint32_t i = 0; i < g_ctx.shared->injectedCount; ++i) {
        if (g_ctx.shared->injected[i].pid == g_ctx.myPid &&
            g_ctx.shared->injected[i].tid == g_ctx.myTid) {
            g_ctx.shared->injected[i].injected = 0;
        }
    }
}

void WriteAck(uint32_t msgId, uint32_t message, WPARAM wp, LPARAM lp, LRESULT result) {
    if (!g_ctx.shared) return;
    LONG idx = InterlockedIncrement(&g_ctx.shared->ackWriteIdx) - 1;
    LONG slot = idx % kMaxAckEntries;
    MessageAck& ack = g_ctx.shared->acks[slot];
    ack.msgId = msgId;
    ack.pid = g_ctx.myPid;
    ack.tid = g_ctx.myTid;
    ack.hwnd = g_ctx.myHwnd;
    ack.message = message;
    ack.wparam = wp;
    ack.lparam = lp;
    ack.result = result;
    ack.processed = 1;
    ack.sentTime = NowMs();
    ack.ackTime = NowMs();
}

InjectRequest* PeekInjectRequest(uint32_t tid) {
    if (!g_ctx.shared) return nullptr;
    LONG w = g_ctx.shared->injectWriteIdx;
    LONG r = g_ctx.shared->injectReadIdx;
    while (r < w) {
        InjectRequest& req = g_ctx.shared->injectReq[r % kMaxInjectReq];
        if (req.targetTid == tid) {
            InterlockedCompareExchange(&g_ctx.shared->injectReadIdx, r + 1, r);
            return &req;
        }
        ++r;
    }
    return nullptr;
}

ApiHookConfig* PeekApiHookRequest(uint32_t tid) {
    if (!g_ctx.shared) return nullptr;
    LONG w = g_ctx.shared->apiHookWriteIdx;
    LONG r = g_ctx.shared->apiHookReadIdx;
    while (r < w) {
        ApiHookConfig& cfg = g_ctx.shared->apiHookReq[r % kMaxApiHooks];
        if (cfg.targetTid == tid) {
            InterlockedCompareExchange(&g_ctx.shared->apiHookReadIdx, r + 1, r);
            return &cfg;
        }
        ++r;
    }
    return nullptr;
}

uint32_t AllocateMsgId() {
    if (!g_ctx.shared) return 0;
    return (uint32_t)InterlockedIncrement(&g_ctx.shared->nextMsgId);
}

void ExecuteInjectRequest(InjectRequest* req) {
    if (!req) return;
    uint32_t msgId = req->msgId;
    if (msgId == 0) msgId = AllocateMsgId();

    LRESULT result = 0;
    switch (req->kind) {
        case InjectKind::PostMessage:
            ::PostMessageW(req->targetHwnd, req->message, req->wparam, req->lparam);
            WriteLog(LogKind::Sent, req->message, req->wparam, req->lparam,
                     L"PostMessage", 0, msgId);
            WriteAck(msgId, req->message, req->wparam, req->lparam, 1);
            break;
        case InjectKind::SendMessage:
            result = ::SendMessageW(req->targetHwnd, req->message, req->wparam, req->lparam);
            WriteLog(LogKind::Sent, req->message, req->wparam, req->lparam,
                     L"SendMessage", (uintptr_t)result, msgId);
            WriteAck(msgId, req->message, req->wparam, req->lparam, result);
            break;
        case InjectKind::ReplaceNext:
            g_ctx.replaceTargetTid = req->targetTid;
            g_ctx.replaceReq = *req;
            g_ctx.replacePending = true;
            WriteLog(LogKind::Info, req->message, req->wparam, req->lparam,
                     L"ReplaceNext queued", 0, msgId);
            break;
        case InjectKind::SendCopyData: {
            COPYDATASTRUCT cds{};
            cds.dwData = req->wparam;
            cds.cbData = req->dataLen;
            cds.lpData = req->data;
            result = ::SendMessageW(req->targetHwnd, WM_COPYDATA,
                           (WPARAM)g_ctx.myHwnd, (LPARAM)&cds);
            WriteLog(LogKind::Sent, WM_COPYDATA, (WPARAM)cds.dwData, (LPARAM)cds.cbData,
                     L"WM_COPYDATA", (uintptr_t)result, msgId);
            WriteAck(msgId, WM_COPYDATA, (WPARAM)cds.dwData, (LPARAM)cds.cbData, result);
            break;
        }
    }
}

uint8_t* FindIatEntry(HMODULE hModule, const char* procName) {
    if (!hModule || !procName) return nullptr;

    uint8_t* base = (uint8_t*)hModule;
    PIMAGE_DOS_HEADER dos = (PIMAGE_DOS_HEADER)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return nullptr;

    PIMAGE_NT_HEADERS nt = (PIMAGE_NT_HEADERS)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return nullptr;

    PIMAGE_IMPORT_DESCRIPTOR importDesc = (PIMAGE_IMPORT_DESCRIPTOR)(
        base + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    if (!importDesc) return nullptr;

    for (; importDesc->Name; ++importDesc) {
        PIMAGE_THUNK_DATA originalThunk = (PIMAGE_THUNK_DATA)(base + importDesc->OriginalFirstThunk);
        PIMAGE_THUNK_DATA iatThunk = (PIMAGE_THUNK_DATA)(base + importDesc->FirstThunk);

        if (!originalThunk) {
            originalThunk = iatThunk;
        }

        for (; originalThunk->u1.AddressOfData; ++originalThunk, ++iatThunk) {
            if (originalThunk->u1.Ordinal & IMAGE_ORDINAL_FLAG) {
                continue;
            }
            PIMAGE_IMPORT_BY_NAME importByName = (PIMAGE_IMPORT_BY_NAME)(base + originalThunk->u1.AddressOfData);
            if (strcmp(importByName->Name, procName) == 0) {
                return (uint8_t*)&iatThunk->u1.Function;
            }
        }
    }
    return nullptr;
}

HMODULE GetTargetModule(const wchar_t* moduleName) {
    HMODULE hMod = nullptr;
    if (moduleName[0] == 0) {
        return GetModuleHandleW(nullptr);
    }

    hMod = GetModuleHandleW(moduleName);
    if (hMod) return hMod;

    hMod = LoadLibraryW(moduleName);
    return hMod;
}

void BuildTrampoline(uint8_t* trampoline, uintptr_t originalFunc, uint32_t& size) {
    size = 0;
    trampoline[size++] = 0xFF;
    trampoline[size++] = 0x25;
    trampoline[size++] = 0x00;
    trampoline[size++] = 0x00;
    trampoline[size++] = 0x00;
    trampoline[size++] = 0x00;
    *(uintptr_t*)(trampoline + size) = originalFunc;
    size += sizeof(uintptr_t);
}

uintptr_t ApplyRedirect(uintptr_t retval, const ApiHookConfig& config, uintptr_t* args) {
    switch (config.redirect) {
        case ApiHookRedirect::ReturnZero:
            return 0;
        case ApiHookRedirect::ReturnOne:
            return 1;
        case ApiHookRedirect::ReturnCustom:
            return config.customReturn;
        case ApiHookRedirect::ModifyArgs:
            if (args) {
                for (int i = 0; i < 4; ++i) {
                    if (config.modifyArgMask & (1ULL << i)) {
                        args[i] = config.modifyArgValues[i];
                    }
                }
            }
            return retval;
        case ApiHookRedirect::LogOnly:
        case ApiHookRedirect::None:
        default:
            return retval;
    }
}

template<int ArgCount>
uintptr_t __stdcall GenericApiHook(uintptr_t arg0, uintptr_t arg1, uintptr_t arg2, uintptr_t arg3) {
    IatHookContext* ctx = nullptr;
    for (uint32_t i = 0; i < g_ctx.iatHookCount; ++i) {
        if (g_ctx.iatHooks[i].installed &&
            (uintptr_t)&GenericApiHook<ArgCount> == g_ctx.iatHooks[i].state.hookFunc) {
            ctx = &g_ctx.iatHooks[i];
            break;
        }
    }
    if (!ctx) return 0;

    uintptr_t args[4] = {arg0, arg1, arg2, arg3};
    if (ctx->config.redirect == ApiHookRedirect::ModifyArgs) {
        for (int i = 0; i < 4 && i < ArgCount; ++i) {
            if (ctx->config.modifyArgMask & (1ULL << i)) {
                args[i] = ctx->config.modifyArgValues[i];
            }
        }
    }

    ctx->state.callCount++;
    ctx->state.lastCallTime = NowMs();

    uintptr_t originalAddr = ctx->originalFunc;
    uintptr_t result = 0;

    __try {
        switch (ArgCount) {
            case 0:
                result = ((uintptr_t(__stdcall*)())originalAddr)();
                break;
            case 1:
                result = ((uintptr_t(__stdcall*)(uintptr_t))originalAddr)(args[0]);
                break;
            case 2:
                result = ((uintptr_t(__stdcall*)(uintptr_t, uintptr_t))originalAddr)(args[0], args[1]);
                break;
            case 3:
                result = ((uintptr_t(__stdcall*)(uintptr_t, uintptr_t, uintptr_t))originalAddr)(args[0], args[1], args[2]);
                break;
            case 4:
            default:
                result = ((uintptr_t(__stdcall*)(uintptr_t, uintptr_t, uintptr_t, uintptr_t))originalAddr)(args[0], args[1], args[2], args[3]);
                break;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        result = (uintptr_t)-1;
    }

    WriteLog(LogKind::ApiHook, 0, (WPARAM)ctx->state.slot, (LPARAM)ctx->config.redirect,
             L"API called", result, ctx->state.slot);

    result = ApplyRedirect(result, ctx->config, nullptr);

    return result;
}

bool InstallIatHook(const ApiHookConfig& config) {
    if (g_ctx.iatHookCount >= kMaxApiHooks) {
        WriteLog(LogKind::Error, 0, (WPARAM)config.slot, 0, L"Max API hooks reached");
        return false;
    }

    HMODULE hTarget = GetTargetModule(config.moduleName);
    if (!hTarget) {
        wchar_t buf[256];
        swprintf_s(buf, L"Failed to load module: %s", config.moduleName);
        WriteLog(LogKind::Error, 0, (WPARAM)config.slot, 0, buf);
        return false;
    }

    uintptr_t* iatEntry = (uintptr_t*)FindIatEntry(hTarget, config.procName);
    if (!iatEntry) {
        wchar_t buf[256];
        swprintf_s(buf, L"API not found in IAT: %S", config.procName);
        WriteLog(LogKind::Error, 0, (WPARAM)config.slot, 0, buf);
        return false;
    }

    uintptr_t originalFunc = *iatEntry;
    if (!originalFunc) {
        WriteLog(LogKind::Error, 0, (WPARAM)config.slot, 0, L"Original function is null");
        return false;
    }

    uintptr_t hookFunc = 0;
    switch (config.redirect) {
        case ApiHookRedirect::ReturnZero:
        case ApiHookRedirect::ReturnOne:
        case ApiHookRedirect::ReturnCustom:
        case ApiHookRedirect::LogOnly:
            hookFunc = (uintptr_t)&GenericApiHook<0>;
            break;
        case ApiHookRedirect::ModifyArgs:
            hookFunc = (uintptr_t)&GenericApiHook<4>;
            break;
        case ApiHookRedirect::None:
        default:
            hookFunc = (uintptr_t)&GenericApiHook<0>;
            break;
    }

    DWORD oldProtect;
    if (!VirtualProtect(iatEntry, sizeof(uintptr_t), PAGE_READWRITE, &oldProtect)) {
        WriteLog(LogKind::Error, 0, (WPARAM)config.slot, 0, L"VirtualProtect failed");
        return false;
    }

    *iatEntry = hookFunc;
    VirtualProtect(iatEntry, sizeof(uintptr_t), oldProtect, &oldProtect);
    FlushInstructionCache(GetCurrentProcess(), iatEntry, sizeof(uintptr_t));

    IatHookContext& ctx = g_ctx.iatHooks[g_ctx.iatHookCount];
    ctx.slot = config.slot;
    ctx.config = config;
    ctx.iatEntry = iatEntry;
    ctx.originalFunc = originalFunc;
    ctx.installed = true;
    ctx.state.slot = config.slot;
    ctx.state.pid = g_ctx.myPid;
    ctx.state.tid = g_ctx.myTid;
    ctx.state.installed = 1;
    ctx.state.callCount = 0;
    ctx.state.originalFunc = originalFunc;
    ctx.state.hookFunc = hookFunc;
    ctx.state.iatEntry = iatEntry;
    ctx.state.installTime = NowMs();
    ctx.state.lastCallTime = 0;
    wcscpy_s(ctx.state.moduleName, config.moduleName);
    strcpy_s(ctx.state.procName, config.procName);

    if (g_ctx.shared) {
        for (uint32_t i = 0; i < g_ctx.shared->apiHookCount; ++i) {
            if (g_ctx.shared->apiHooks[i].slot == config.slot) {
                g_ctx.shared->apiHooks[i] = ctx.state;
                break;
            }
        }
        if (g_ctx.shared->apiHookCount < kMaxApiHooks) {
            bool found = false;
            for (uint32_t i = 0; i < g_ctx.shared->apiHookCount; ++i) {
                if (g_ctx.shared->apiHooks[i].slot == config.slot) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                g_ctx.shared->apiHooks[g_ctx.shared->apiHookCount] = ctx.state;
                g_ctx.shared->apiHookCount++;
            }
        }
    }

    g_ctx.iatHookCount++;

    wchar_t buf[256];
    swprintf_s(buf, L"API Hook installed: %S", config.procName);
    WriteLog(LogKind::ApiHook, 0, (WPARAM)config.slot, (LPARAM)config.redirect, buf);

    return true;
}

bool RemoveIatHook(uint32_t slot) {
    for (uint32_t i = 0; i < g_ctx.iatHookCount; ++i) {
        if (g_ctx.iatHooks[i].slot == slot && g_ctx.iatHooks[i].installed) {
            IatHookContext& ctx = g_ctx.iatHooks[i];

            DWORD oldProtect;
            if (VirtualProtect(ctx.iatEntry, sizeof(uintptr_t), PAGE_READWRITE, &oldProtect)) {
                *ctx.iatEntry = ctx.originalFunc;
                VirtualProtect(ctx.iatEntry, sizeof(uintptr_t), oldProtect, &oldProtect);
                FlushInstructionCache(GetCurrentProcess(), ctx.iatEntry, sizeof(uintptr_t));
            }

            ctx.installed = false;
            ctx.state.installed = 0;

            if (g_ctx.shared) {
                for (uint32_t j = 0; j < g_ctx.shared->apiHookCount; ++j) {
                    if (g_ctx.shared->apiHooks[j].slot == slot) {
                        g_ctx.shared->apiHooks[j].installed = 0;
                        break;
                    }
                }
            }

            wchar_t buf[256];
            swprintf_s(buf, L"API Hook removed: %S", ctx.config.procName);
            WriteLog(LogKind::ApiHook, 0, (WPARAM)slot, 0, buf);

            for (uint32_t j = i; j < g_ctx.iatHookCount - 1; ++j) {
                g_ctx.iatHooks[j] = g_ctx.iatHooks[j + 1];
            }
            g_ctx.iatHookCount--;

            return true;
        }
    }
    return false;
}

void RemoveAllIatHooks() {
    for (int i = (int)g_ctx.iatHookCount - 1; i >= 0; --i) {
        RemoveIatHook(g_ctx.iatHooks[i].slot);
    }
}

void ProcessApiHookRequests() {
    ApiHookConfig* cfg = PeekApiHookRequest(g_ctx.myTid);
    while (cfg) {
        if (cfg->action == ApiHookAction::Install) {
            InstallIatHook(*cfg);
        } else if (cfg->action == ApiHookAction::Remove) {
            RemoveIatHook(cfg->slot);
        }
        cfg = PeekApiHookRequest(g_ctx.myTid);
    }
}

LRESULT CALLBACK GetMsgProc(int code, WPARAM wParam, LPARAM lParam) {
    if (code >= 0) {
        MSG* msg = (MSG*)lParam;
        if (msg && msg->message != 0) {
            g_ctx.messagesHandled.fetch_add(1, std::memory_order_relaxed);
            g_ctx.myHwnd = msg->hwnd;

            if (g_ctx.replacePending &&
                g_ctx.replaceTargetTid == g_ctx.myTid) {
                uint32_t msgId = g_ctx.replaceReq.msgId;
                if (msgId == 0) msgId = AllocateMsgId();

                msg->message = g_ctx.replaceReq.message;
                msg->wParam = g_ctx.replaceReq.wparam;
                msg->lParam = g_ctx.replaceReq.lparam;
                msg->hwnd   = g_ctx.replaceReq.targetHwnd ? g_ctx.replaceReq.targetHwnd : msg->hwnd;
                g_ctx.replacePending = false;

                WriteLog(LogKind::Intercept, msg->message, msg->wParam, msg->lParam,
                         L"Replaced", 0, msgId);
                WriteAck(msgId, msg->message, msg->wParam, msg->lParam, 1);
            }

            if (msg->message == kInjectMsg && g_ctx.shared) {
                InjectRequest* req = PeekInjectRequest(g_ctx.myTid);
                if (req) ExecuteInjectRequest(req);
            }

            if (msg->message == kApiHookInstallMsg && g_ctx.shared) {
                ProcessApiHookRequests();
            }

            if (msg->message == kApiHookRemoveMsg && g_ctx.shared) {
                ProcessApiHookRequests();
            }

            if (msg->message == kRequestUnloadMsg && g_ctx.shared) {
                UnregisterInjected();
                RemoveAllIatHooks();
                WriteLog(LogKind::Status, 0, 0, 0, L"Unload requested");
                if (g_ctx.hHook) {
                    HHOOK h = g_ctx.hHook;
                    g_ctx.hHook = nullptr;
                    ::UnhookWindowsHookEx(h);
                }
            }

            if (g_ctx.shared &&
                g_ctx.shared->injectedCount < 64) {
                for (uint32_t i = 0; i < g_ctx.shared->injectedCount; ++i) {
                    if (g_ctx.shared->injected[i].tid == g_ctx.myTid) {
                        g_ctx.shared->injected[i].lastActivity = NowMs();
                        g_ctx.shared->injected[i].messagesHandled =
                            g_ctx.messagesHandled.load(std::memory_order_relaxed);
                        g_ctx.shared->injected[i].hwnd = g_ctx.myHwnd;
                        break;
                    }
                }
            }
        }
    }
    return CallNextHookEx(g_ctx.hHook, code, wParam, lParam);
}

} // namespace

extern "C" __declspec(dllexport)
HHOOK InstallGetMsgHook() {
    if (g_ctx.hHook) return g_ctx.hHook;
    g_ctx.myPid = GetCurrentProcessId();
    g_ctx.myTid = GetCurrentThreadId();
    if (!AttachToShared()) {
        return nullptr;
    }
    g_ctx.hHook = ::SetWindowsHookExW(WH_GETMESSAGE, GetMsgProc, g_ctx.hModule, g_ctx.myTid);
    if (g_ctx.hHook) {
        RegisterInjected();
        WriteLog(LogKind::Status, 0, 0, 0, L"Hook installed");
    }
    return g_ctx.hHook;
}

extern "C" __declspec(dllexport)
BOOL RemoveGetMsgHook() {
    RemoveAllIatHooks();
    if (g_ctx.hHook) {
        HHOOK h = g_ctx.hHook;
        g_ctx.hHook = nullptr;
        ::UnhookWindowsHookEx(h);
    }
    UnregisterInjected();
    DetachShared();
    return TRUE;
}

extern "C" __declspec(dllexport)
LRESULT CALLBACK InjectorWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == kInjectMsg && g_ctx.shared) {
        InjectRequest* req = PeekInjectRequest(g_ctx.myTid);
        if (req) ExecuteInjectRequest(req);
    }
    if (msg == kApiHookInstallMsg && g_ctx.shared) {
        ProcessApiHookRequests();
    }
    if (msg == kRequestUnloadMsg) {
        RemoveGetMsgHook();
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        g_ctx.hModule = hModule;
        g_ctx.myPid = GetCurrentProcessId();
        g_ctx.myTid = GetCurrentThreadId();
    } else if (reason == DLL_PROCESS_DETACH) {
        RemoveAllIatHooks();
        if (g_ctx.hHook) {
            ::UnhookWindowsHookEx(g_ctx.hHook);
            g_ctx.hHook = nullptr;
        }
        DetachShared();
    }
    return TRUE;
}
