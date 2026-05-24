#include "pmi/app.h"

#include <windows.h>
#include <psapi.h>
#include <string>
#include <vector>

namespace pmi {

struct EnumContext {
    std::vector<ProcessInfo>* list;
};

static BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam) {
    auto* ctx = (EnumContext*)lParam;
    if (!IsWindowVisible(hwnd)) return TRUE;

    DWORD pid = 0;
    DWORD tid = GetWindowThreadProcessId(hwnd, &pid);
    if (pid == 0 || tid == 0) return TRUE;

    wchar_t title[512] = {};
    GetWindowTextW(hwnd, title, 512);
    if (title[0] == 0) return TRUE;

    wchar_t cls[256] = {};
    GetClassNameW(hwnd, cls, 256);

    ProcessInfo info{};
    info.pid = pid;
    info.tid = tid;
    info.hwnd = hwnd;
    info.title = title;
    info.className = cls;
    info.processName = ProcessEnumerator::GetProcessName(pid);

    ctx->list->push_back(info);
    return TRUE;
}

std::vector<ProcessInfo> ProcessEnumerator::EnumerateTopLevel() {
    std::vector<ProcessInfo> list;
    EnumContext ctx{&list};
    EnumWindows(EnumWindowsProc, (LPARAM)&ctx);
    return list;
}

std::wstring ProcessEnumerator::GetProcessName(uint32_t pid) {
    std::wstring name;
    HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!hProc) return L"<unknown>";

    wchar_t path[MAX_PATH] = {};
    DWORD len = MAX_PATH;
    if (QueryFullProcessImageNameW(hProc, 0, path, &len)) {
        const wchar_t* slash = wcsrchr(path, L'\\');
        name = slash ? slash + 1 : path;
    } else {
        name = L"<unknown>";
    }
    CloseHandle(hProc);
    return name;
}

} // namespace pmi
