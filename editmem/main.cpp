#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <commctrl.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdint.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

#pragma comment(lib, "comctl32.lib")

#define IDC_PROC_LIST       1001
#define IDC_REFRESH_BTN     1002
#define IDC_OPEN_BTN        1003
#define IDC_TYPE_COMBO      1004
#define IDC_SCAN_COMBO      1005
#define IDC_VALUE_EDIT      1006
#define IDC_FIRST_SCAN      1007
#define IDC_NEXT_SCAN       1008
#define IDC_RESULT_LIST     1009
#define IDC_ADDR_LIST       1010
#define IDC_ADD_BTN         1011
#define IDC_REMOVE_BTN      1012
#define IDC_EDIT_BTN        1013
#define IDC_LOCK_CHK        1014
#define IDC_PTR_BTN         1015
#define IDC_STATUS          1016
#define IDC_TIMER           1100

#define COL_ADDRESS         0
#define COL_TYPE            1
#define COL_VALUE           2
#define COL_LOCKED          3

enum ValueType {
    VT_I32 = 0,
    VT_FLOAT,
    VT_DOUBLE,
    VT_BYTE,
    VT_SHORT,
    VT_LONG,
    VT_BYTEARRAY
};

enum ScanType {
    ST_EXACT = 0,
    ST_BIGGER,
    ST_SMALLER,
    ST_BETWEEN,
    ST_UNCHANGED,
    ST_CHANGED,
    ST_INCREASED,
    ST_DECREASED
};

struct MemoryMatch {
    uintptr_t address;
    int type;
    std::vector<unsigned char> data;
};

struct AddressEntry {
    uintptr_t address;
    int type;
    bool locked;
    std::vector<unsigned char> lockedData;
    std::wstring comment;
};

struct AppState {
    HANDLE hProcess;
    DWORD pid;
    std::wstring processName;
    std::vector<MemoryMatch> matches;
    std::vector<AddressEntry> addresses;
    int selectedType;
    int selectedScan;
    int selectedResult;
    int selectedAddress;
    bool firstScanDone;
} g_app = { nullptr, 0, L"", {}, {}, VT_I32, ST_EXACT, -1, -1, false };

HWND g_hwnd = nullptr;
HWND g_procList = nullptr;
HWND g_typeCombo = nullptr;
HWND g_scanCombo = nullptr;
HWND g_valueEdit = nullptr;
HWND g_firstScan = nullptr;
HWND g_nextScan = nullptr;
HWND g_resultList = nullptr;
HWND g_addrList = nullptr;
HWND g_lockChk = nullptr;
HWND g_statusBar = nullptr;

static const wchar_t* g_typeNames[] = {
    L"Int (4 bytes)", L"Float", L"Double", L"Byte", L"Short (2 bytes)",
    L"Long (8 bytes)", L"Byte Array"
};

static int g_typeSizes[] = { 4, 4, 8, 1, 2, 8, 0 };

static std::wstring Utf8ToWide(const char* s) {
    if (!s || !*s) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
    if (len <= 0) return L"";
    std::wstring w(len - 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, s, -1, w.data(), len);
    return w;
}

static std::string WidetoUtf8(const std::wstring& w) {
    if (w.empty()) return "";
    int len = WidetoChar(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (len <= 0) return "";
    std::string a(len - 1, 0);
    WidetoChar(CP_UTF8, 0, w.c_str(), -1, a.data(), len, nullptr, nullptr);
    return a;
}

void SetStatus(const wchar_t* msg) {
    if (g_statusBar) SendMessageW(g_statusBar, SB_SETTEXTW, 0, (LPARAM)msg);
}

void RefreshProcessList() {
    ListView_DeleteAllItems(g_procList);
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE) { SetStatus(L"无法枚举进程"); return; }
    PROCESSENTRY32W pe = { sizeof(pe) };
    int idx = 0;
    if (Process32FirstW(hSnap, &pe)) {
        do {
            wchar_t pidStr[32];
            swprintf_s(pidStr, L"%lu", pe.th32ProcessID);
            LVITEMW item = { 0 };
            item.mask = LVIF_TEXT | LVIF_PARAM;
            item.iItem = idx;
            item.pszText = pe.szExeFile;
            item.lParam = pe.th32ProcessID;
            ListView_InsertItem(g_procList, &item);
            LVITEMW sub = { 0 };
            sub.mask = LVIF_TEXT;
            sub.iItem = idx;
            sub.iSubItem = 1;
            sub.pszText = pidStr;
            ListView_SetItem(g_procList, &sub);
            idx++;
        } while (Process32NextW(hSnap, &pe));
    }
    CloseHandle(hSnap);
    wchar_t buf[128];
    swprintf_s(buf, L"已列出 %d 个进程", idx);
    SetStatus(buf);
}

void OpenSelectedProcess() {
    int sel = ListView_GetNextItem(g_procList, -1, LVNI_SELECTED);
    if (sel < 0) { SetStatus(L"请先选择一个进程"); return; }
    LVITEMW item = { 0 };
    item.mask = LVIF_PARAM | LVIF_TEXT;
    item.iItem = sel;
    wchar_t name[260];
    item.pszText = name;
    item.cchTextMax = 260;
    ListView_GetItem(g_procList, &item);
    DWORD pid = (DWORD)item.lParam;
    if (g_app.hProcess) { CloseHandle(g_app.hProcess); g_app.hProcess = nullptr; }
    g_app.hProcess = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE |
        PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION, FALSE, pid);
    if (!g_app.hProcess) {
        wchar_t buf[256];
        swprintf_s(buf, L"打开进程失败 (PID %lu) 错误 %lu", pid, GetLastError());
        SetStatus(buf);
        return;
    }
    g_app.pid = pid;
    g_app.processName = name;
    g_app.firstScanDone = false;
    g_app.matches.clear();
    ListView_DeleteAllItems(g_resultList);
    wchar_t buf[256];
    swprintf_s(buf, L"已附加: %s (PID %lu)", name, pid);
    SetStatus(buf);
}

static size_t TypeSize(int type, const char* bytes = nullptr) {
    if (type == VT_BYTEARRAY) {
        if (!bytes) return 0;
        size_t n = 0;
        while (bytes && *bytes) { if (*bytes != ' ' && *bytes != '?' && !isspace((unsigned char)*bytes)) n++; bytes++; }
        return n / 2;
    }
    return g_typeSizes[type];
}

static bool ParseValueBytes(int type, const char* text, std::vector<unsigned char>& out) {
    out.clear();
    if (type == VT_BYTEARRAY) {
        size_t n = 0;
        const char* p = text;
        while (*p) {
            if (*p == ' ' || *p == '\t' || *p == '?' || isspace((unsigned char)*p)) { p++; continue; }
            if (!isxdigit((unsigned char)*p)) return false;
            n++; p++;
        }
        if (n == 0 || (n % 2) != 0) return false;
        out.resize(n / 2, 0);
        size_t i = 0;
        p = text;
        while (*p) {
            if (*p == ' ' || *p == '\t' || *p == '?' || isspace((unsigned char)*p)) { p++; continue; }
            char tmp[3] = { p[0], p[1], 0 };
            out[i++] = (unsigned char)strtol(tmp, nullptr, 16);
            p += 2;
        }
        return true;
    }
    int sz = g_typeSizes[type];
    out.resize(sz, 0);
    if (type == VT_FLOAT || type == VT_DOUBLE) {
        double v = atof(text);
        if (type == VT_FLOAT) { float f = (float)v; memcpy(out.data(), &f, 4); }
        else { memcpy(out.data(), &v, 8); }
        return true;
    }
    long long v = _strtoi64(text, nullptr, 0);
    switch (type) {
    case VT_I32: { int x = (int)v; memcpy(out.data(), &x, 4); } break;
    case VT_BYTE: { unsigned char x = (unsigned char)v; memcpy(out.data(), &x, 1); } break;
    case VT_SHORT: { short x = (short)v; memcpy(out.data(), &x, 2); } break;
    case VT_LONG: { memcpy(out.data(), &v, 8); } break;
    }
    return true;
}

static bool ByteArrayMatches(const unsigned char* mem, const std::vector<unsigned char>& pattern,
    const char* text) {
    (void)pattern;
    const char* p = text;
    size_t idx = 0;
    while (*p) {
        if (*p == ' ' || *p == '\t' || isspace((unsigned char)*p)) { p++; continue; }
        if (*p == '?') {
            while (*p == '?' || *p == ' ') p++;
            idx++;
            continue;
        }
        if (!isxdigit((unsigned char)*p)) return false;
        char tmp[3] = { p[0], p[1], 0 };
        unsigned char b = (unsigned char)strtol(tmp, nullptr, 16);
        if (mem[idx] != b) return false;
        idx++;
        p += 2;
    }
    return true;
}

static bool CompareValue(int type, int scan, const unsigned char* mem,
    const std::vector<unsigned char>& value, const std::vector<unsigned char>& prev,
    const char* text) {
    switch (scan) {
    case ST_EXACT:
        if (type == VT_BYTEARRAY) return ByteArrayMatches(mem, value, text);
        return memcmp(mem, value.data(), value.size()) == 0;
    case ST_BIGGER: {
        if (type == VT_FLOAT || type == VT_DOUBLE) {
            double mv = (type == VT_FLOAT) ? *(float*)mem : *(double*)mem;
            double vv = (type == VT_FLOAT) ? *(float*)value.data() : *(double*)value.data();
            return mv > vv;
        }
        long long mv = 0, vv = 0;
        memcpy(&mv, mem, value.size());
        memcpy(&vv, value.data(), value.size());
        return mv > vv;
    }
    case ST_SMALLER: {
        if (type == VT_FLOAT || type == VT_DOUBLE) {
            double mv = (type == VT_FLOAT) ? *(float*)mem : *(double*)mem;
            double vv = (type == VT_FLOAT) ? *(float*)value.data() : *(double*)value.data();
            return mv < vv;
        }
        long long mv = 0, vv = 0;
        memcpy(&mv, mem, value.size());
        memcpy(&vv, value.data(), value.size());
        return mv < vv;
    }
    case ST_UNCHANGED:
        return prev.size() && memcmp(mem, prev.data(), prev.size()) == 0;
    case ST_CHANGED:
        return prev.size() && memcmp(mem, prev.data(), prev.size()) != 0;
    case ST_INCREASED: {
        if (prev.empty()) return false;
        if (type == VT_FLOAT || type == VT_DOUBLE) {
            double mv = (type == VT_FLOAT) ? *(float*)mem : *(double*)mem;
            double pv = (type == VT_FLOAT) ? *(float*)prev.data() : *(double*)prev.data();
            return mv > pv;
        }
        long long mv = 0, pv = 0;
        memcpy(&mv, mem, value.size());
        memcpy(&pv, prev.data(), prev.size());
        return mv > pv;
    }
    case ST_DECREASED: {
        if (prev.empty()) return false;
        if (type == VT_FLOAT || type == VT_DOUBLE) {
            double mv = (type == VT_FLOAT) ? *(float*)mem : *(double*)mem;
            double pv = (type == VT_FLOAT) ? *(float*)prev.data() : *(double*)prev.data();
            return mv < pv;
        }
        long long mv = 0, pv = 0;
        memcpy(&mv, mem, value.size());
        memcpy(&pv, prev.data(), prev.size());
        return mv < pv;
    }
    }
    return false;
}

static std::wstring FormatValue(const std::vector<unsigned char>& data, int type) {
    wchar_t t[128];
    switch (type) {
    case VT_I32: { int v = 0; memcpy(&v, data.data(), 4); swprintf_s(t, L"%d", v); } break;
    case VT_FLOAT: { float v = 0; memcpy(&v, data.data(), 4); swprintf_s(t, L"%f", v); } break;
    case VT_DOUBLE: { double v = 0; memcpy(&v, data.data(), 8); swprintf_s(t, L"%f", v); } break;
    case VT_BYTE: { swprintf_s(t, L"%u", (unsigned)data[0]); } break;
    case VT_SHORT: { short v = 0; memcpy(&v, data.data(), 2); swprintf_s(t, L"%d", (int)v); } break;
    case VT_LONG: { long long v = 0; memcpy(&v, data.data(), 8); swprintf_s(t, L"%lld", v); } break;
    case VT_BYTEARRAY: {
        std::wstring s;
        for (size_t j = 0; j < data.size() && j < 16; j++) {
            wchar_t tt[8]; swprintf_s(tt, L"%02X ", data[j]); s += tt;
        }
        return s;
    }
    }
    return t;
}

void RefreshResultList() {
    ListView_DeleteAllItems(g_resultList);
    wchar_t buf[128];
    for (size_t i = 0; i < g_app.matches.size() && i < 50000; i++) {
        const auto& m = g_app.matches[i];
        swprintf_s(buf, L"0x%llX", (unsigned long long)m.address);
        LVITEMW it = { 0 }; it.mask = LVIF_TEXT; it.iItem = (int)i;
        it.pszText = buf; ListView_InsertItem(g_resultList, &it);
        it.iSubItem = 1; it.pszText = (LPWSTR)g_typeNames[m.type];
        ListView_SetItem(g_resultList, &it);
        std::wstring vs = FormatValue(m.data, m.type);
        it.iSubItem = 2; it.pszText = (LPWSTR)vs.c_str();
        ListView_SetItem(g_resultList, &it);
    }
    wchar_t st[128];
    swprintf_s(st, L"匹配: %zu 项 (显示前50000)", g_app.matches.size());
    SetStatus(st);
}

void ReadMatchValue(MemoryMatch& m) {
    if (!g_app.hProcess) return;
    SIZE_T sz = m.data.size();
    std::vector<unsigned char> buf(sz);
    SIZE_T rd = 0;
    if (ReadProcessMemory(g_app.hProcess, (LPCVOID)m.address, buf.data(), sz, &rd) && rd == sz) {
        m.data = std::move(buf);
    }
}

void DoFirstScan() {
    if (!g_app.hProcess) { SetStatus(L"请先附加到进程"); return; }
    wchar_t wtext[1024] = { 0 };
    GetWindowTextW(g_valueEdit, wtext, 1024);
    std::string text = WidetoUtf8(wtext);
    g_app.selectedType = (int)SendMessage(g_typeCombo, CB_GETCURSEL, 0, 0);
    g_app.selectedScan = (int)SendMessage(g_scanCombo, CB_GETCURSEL, 0, 0);
    if (g_app.selectedType < 0) g_app.selectedType = VT_I32;
    if (g_app.selectedScan < 0) g_app.selectedScan = ST_EXACT;

    size_t sz = TypeSize(g_app.selectedType, text.c_str());
    if (sz == 0) { SetStatus(L"无法确定数据大小"); return; }

    std::vector<unsigned char> value;
    if (g_app.selectedType == VT_BYTEARRAY || g_app.selectedScan == ST_EXACT ||
        g_app.selectedScan == ST_BIGGER || g_app.selectedScan == ST_SMALLER) {
        if (!ParseValueBytes(g_app.selectedType, text.c_str(), value)) { SetStatus(L"解析数值失败"); return; }
        if (g_app.selectedType != VT_BYTEARRAY) value.resize(sz, 0);
    }

    g_app.matches.clear();
    SetStatus(L"首次扫描中...");

    uintptr_t addr = 0;
    MEMORY_BASIC_INFORMATION mbi;
    size_t count = 0;
    std::vector<unsigned char> buffer(4 * 1024 * 1024);
    while (VirtualQueryEx(g_app.hProcess, (LPCVOID)addr, &mbi, sizeof(mbi))) {
        if (mbi.State == MEM_COMMIT &&
            (mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) &&
            !(mbi.Protect & PAGE_GUARD)) {
            uintptr_t base = (uintptr_t)mbi.BaseAddress;
            size_t regionSize = mbi.RegionSize;
            if (buffer.size() < regionSize) buffer.resize(regionSize);
            SIZE_T read = 0;
            if (ReadProcessMemory(g_app.hProcess, (LPCVOID)base, buffer.data(), regionSize, &read) && read >= sz) {
                for (size_t off = 0; off + sz <= read; off += sz) {
                    if (CompareValue(g_app.selectedType, g_app.selectedScan,
                        buffer.data() + off, value, {}, text.c_str())) {
                        MemoryMatch m;
                        m.address = base + off;
                        m.type = g_app.selectedType;
                        m.data.assign(buffer.begin() + off, buffer.begin() + off + sz);
                        g_app.matches.push_back(std::move(m));
                        count++;
                        if (count >= 200000) break;
                    }
                }
            }
        }
        addr = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
        if (addr == 0) break;
        if (count >= 200000) break;
    }
    g_app.firstScanDone = true;
    RefreshResultList();
}

void DoNextScan() {
    if (!g_app.firstScanDone || !g_app.hProcess) { SetStatus(L"请先执行首次扫描"); return; }
    wchar_t wtext[1024] = { 0 };
    GetWindowTextW(g_valueEdit, wtext, 1024);
    std::string text = WidetoUtf8(wtext);
    g_app.selectedScan = (int)SendMessage(g_scanCombo, CB_GETCURSEL, 0, 0);
    if (g_app.selectedScan < 0) g_app.selectedScan = ST_EXACT;

    std::vector<unsigned char> value;
    bool needValue = (g_app.selectedScan == ST_EXACT || g_app.selectedScan == ST_BIGGER ||
        g_app.selectedScan == ST_SMALLER);
    if (needValue && g_app.selectedType != VT_BYTEARRAY) {
        if (!ParseValueBytes(g_app.selectedType, text.c_str(), value)) { SetStatus(L"解析数值失败"); return; }
        value.resize(TypeSize(g_app.selectedType, text.c_str()), 0);
    } else if (needValue && g_app.selectedType == VT_BYTEARRAY) {
        if (!ParseValueBytes(g_app.selectedType, text.c_str(), value)) { SetStatus(L"解析字节数组失败"); return; }
    }

    SetStatus(L"再次扫描中...");
    std::vector<MemoryMatch> newMatches;
    std::vector<unsigned char> buf(32);
    for (auto& m : g_app.matches) {
        SIZE_T sz = m.data.size();
        buf.resize(sz);
        SIZE_T rd = 0;
        if (!ReadProcessMemory(g_app.hProcess, (LPCVOID)m.address, buf.data(), sz, &rd) || rd != sz)
            continue;
        std::vector<unsigned char> prev = m.data;
        if (CompareValue(g_app.selectedType, g_app.selectedScan, buf.data(), value, prev, text.c_str())) {
            m.data = buf;
            newMatches.push_back(std::move(m));
        }
    }
    g_app.matches.swap(newMatches);
    RefreshResultList();
}

std::wstring ReadValueString(uintptr_t addr, int type) {
    if (!g_app.hProcess) return L"";
    size_t sz = (type == VT_BYTEARRAY) ? 32 : g_typeSizes[type];
    std::vector<unsigned char> buf(sz);
    SIZE_T rd = 0;
    if (!ReadProcessMemory(g_app.hProcess, (LPCVOID)addr, buf.data(), sz, &rd)) return L"???";
    buf.resize(rd);
    return FormatValue(buf, type);
}

void RefreshAddressList() {
    ListView_DeleteAllItems(g_addrList);
    wchar_t buf[128];
    for (size_t i = 0; i < g_app.addresses.size(); i++) {
        const auto& a = g_app.addresses[i];
        swprintf_s(buf, L"0x%llX", (unsigned long long)a.address);
        LVITEMW it = { 0 }; it.mask = LVIF_TEXT; it.iItem = (int)i;
        it.pszText = buf; ListView_InsertItem(g_addrList, &it);
        it.iSubItem = 1; it.pszText = (LPWSTR)g_typeNames[a.type];
        ListView_SetItem(g_addrList, &it);
        std::wstring vs = a.locked ? L"(locked)" : ReadValueString(a.address, a.type);
        it.iSubItem = 2; it.pszText = (LPWSTR)vs.c_str();
        ListView_SetItem(g_addrList, &it);
        it.iSubItem = 3; it.pszText = (LPWSTR)(a.locked ? L"YES" : L"NO");
        ListView_SetItem(g_addrList, &it);
    }
}

void AddSelectedToAddresses() {
    int sel = ListView_GetNextItem(g_resultList, -1, LVNI_SELECTED);
    if (sel < 0 || (size_t)sel >= g_app.matches.size()) { SetStatus(L"请先选择扫描结果"); return; }
    const auto& m = g_app.matches[sel];
    for (auto& a : g_app.addresses) if (a.address == m.address && a.type == m.type) return;
    AddressEntry e; e.address = m.address; e.type = m.type; e.locked = false;
    e.lockedData = m.data;
    g_app.addresses.push_back(e);
    RefreshAddressList();
}

void RemoveSelectedAddress() {
    int sel = ListView_GetNextItem(g_addrList, -1, LVNI_SELECTED);
    if (sel < 0 || (size_t)sel >= g_app.addresses.size()) return;
    g_app.addresses.erase(g_app.addresses.begin() + sel);
    RefreshAddressList();
}

void ToggleLockSelected() {
    int sel = ListView_GetNextItem(g_addrList, -1, LVNI_SELECTED);
    if (sel < 0 || (size_t)sel >= g_app.addresses.size()) return;
    auto& a = g_app.addresses[sel];
    a.locked = !a.locked;
    if (a.locked) {
        size_t sz = (a.type == VT_BYTEARRAY) ? a.lockedData.size() : g_typeSizes[a.type];
        a.lockedData.resize(sz);
        if (g_app.hProcess) {
            SIZE_T rd = 0;
            ReadProcessMemory(g_app.hProcess, (LPCVOID)a.address, a.lockedData.data(), sz, &rd);
        }
    }
    SendMessage(g_lockChk, BM_SETCHECK, a.locked ? BST_CHECKED : BST_UNCHECKED, 0);
    RefreshAddressList();
}

void EditSelectedAddressValue() {
    int sel = ListView_GetNextItem(g_addrList, -1, LVNI_SELECTED);
    if (sel < 0 || (size_t)sel >= g_app.addresses.size()) { SetStatus(L"请选择地址"); return; }
    if (!g_app.hProcess) { SetStatus(L"未附加进程"); return; }
    auto& a = g_app.addresses[sel];
    if (IDOK != MessageBoxW(g_hwnd,
        L"请在主窗口的数值输入框中输入新数值，然后按确定",
        L"编辑数值", MB_OKCANCEL | MB_ICONINFORMATION)) return;
    wchar_t wbuf[256] = { 0 };
    GetWindowTextW(g_valueEdit, wbuf, 256);
    std::string buf = WidetoUtf8(wbuf);
    if (buf.empty()) { SetStatus(L"数值为空"); return; }
    std::vector<unsigned char> data;
    if (!ParseValueBytes(a.type, buf.c_str(), data)) { SetStatus(L"解析数值失败"); return; }
    size_t sz = (a.type == VT_BYTEARRAY) ? data.size() : g_typeSizes[a.type];
    if (a.type != VT_BYTEARRAY) data.resize(sz, 0);
    SIZE_T w = 0;
    if (!WriteProcessMemory(g_app.hProcess, (LPVOID)a.address, data.data(), data.size(), &w)) {
        wchar_t msg[256]; swprintf_s(msg, L"写入失败 错误 %lu", GetLastError());
        SetStatus(msg);
        return;
    }
    if (a.locked) a.lockedData = data;
    RefreshAddressList();
    SetStatus(L"写入成功");
}

void DoPointerScan() {
    if (!g_app.hProcess) { SetStatus(L"请先附加进程"); return; }
    int sel = ListView_GetNextItem(g_addrList, -1, LVNI_SELECTED);
    if (sel < 0) { SetStatus(L"请选择一个目标地址"); return; }
    uintptr_t target = g_app.addresses[sel].address;

    if (IDCANCEL == MessageBoxW(g_hwnd,
        L"将对当前选中地址执行基础指针扫描\n默认深度=3, 偏移范围=0x1000\n按确定继续",
        L"指针扫描", MB_OKCANCEL)) return;

    SetStatus(L"指针扫描中...");
    std::vector<std::pair<uintptr_t, std::vector<intptr_t>>> results;
    intptr_t range = 0x1000;

    uintptr_t addr = 0;
    MEMORY_BASIC_INFORMATION mbi;
    std::vector<unsigned char> buf(4 * 1024 * 1024);
    while (VirtualQueryEx(g_app.hProcess, (LPCVOID)addr, &mbi, sizeof(mbi))) {
        if (mbi.State == MEM_COMMIT &&
            (mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) &&
            !(mbi.Protect & PAGE_GUARD)) {
            uintptr_t base = (uintptr_t)mbi.BaseAddress;
            size_t regionSize = mbi.RegionSize;
            if (buf.size() < regionSize) buf.resize(regionSize);
            SIZE_T rd = 0;
            if (ReadProcessMemory(g_app.hProcess, (LPCVOID)base, buf.data(), regionSize, &rd) && rd >= 8) {
                for (size_t off = 0; off + 8 <= rd; off += 8) {
                    uintptr_t ptrVal = 0;
                    memcpy(&ptrVal, buf.data() + off, sizeof(uintptr_t));
                    for (intptr_t off2 = 0; off2 <= range && off2 >= -range; off2 += 4) {
                        uintptr_t candidate = ptrVal + off2;
                        if (candidate == target && off2 >= 0) {
                            if (results.size() < 200) {
                                results.push_back({ base + off, { off2 } });
                            }
                            break;
                        }
                    }
                }
            }
        }
        addr = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
        if (addr == 0) break;
        if (results.size() >= 200) break;
    }

    std::wstring msg;
    msg += L"指针扫描结果 (前200条):\n";
    for (auto& r : results) {
        wchar_t line[128];
        swprintf_s(line, L"基址: 0x%llX + 偏移: 0x%llX\n",
            (unsigned long long)r.first, (unsigned long long)r.second[0]);
        msg += line;
    }
    if (results.empty()) msg = L"未找到指针链";
    MessageBoxW(g_hwnd, msg.c_str(), L"指针扫描结果", MB_OK);
    SetStatus(L"指针扫描完成");
}

void UpdateLocks() {
    if (!g_app.hProcess) return;
    for (auto& a : g_app.addresses) {
        if (!a.locked || a.lockedData.empty()) continue;
        SIZE_T w = 0;
        WriteProcessMemory(g_app.hProcess, (LPVOID)a.address, a.lockedData.data(), a.lockedData.size(), &w);
    }
}

void OnTimer() {
    UpdateLocks();
    RefreshAddressList();
}

LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CREATE: {
        g_hwnd = h;
        INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES };
        InitCommonControlsEx(&icc);

        CreateWindowExW(0, L"STATIC", L"进程列表", WS_CHILD | WS_VISIBLE,
            10, 8, 200, 20, h, 0, 0, 0);
        g_procList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
            10, 30, 260, 220, h, (HMENU)IDC_PROC_LIST, 0, 0);
        LVCOLUMNW col = { 0 }; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        col.cx = 140; col.pszText = (LPWSTR)L"名称"; col.iSubItem = 0;
        ListView_InsertColumn(g_procList, 0, &col);
        col.cx = 80; col.pszText = (LPWSTR)L"PID"; col.iSubItem = 1;
        ListView_InsertColumn(g_procList, 1, &col);
        ListView_SetExtendedListViewStyle(g_procList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

        CreateWindowW(L"BUTTON", L"刷新", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            10, 255, 80, 28, h, (HMENU)IDC_REFRESH_BTN, 0, 0);
        CreateWindowW(L"BUTTON", L"打开", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            100, 255, 80, 28, h, (HMENU)IDC_OPEN_BTN, 0, 0);

        CreateWindowExW(0, L"STATIC", L"数值类型:", WS_CHILD | WS_VISIBLE,
            290, 10, 80, 20, h, 0, 0, 0);
        g_typeCombo = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
            375, 8, 160, 200, h, (HMENU)IDC_TYPE_COMBO, 0, 0);
        for (int i = 0; i < 7; i++) SendMessageW(g_typeCombo, CB_ADDSTRING, 0, (LPARAM)g_typeNames[i]);
        SendMessage(g_typeCombo, CB_SETCURSEL, 0, 0);

        CreateWindowExW(0, L"STATIC", L"扫描类型:", WS_CHILD | WS_VISIBLE,
            550, 10, 80, 20, h, 0, 0, 0);
        g_scanCombo = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
            635, 8, 140, 200, h, (HMENU)IDC_SCAN_COMBO, 0, 0);
        const wchar_t* scans[] = { L"精确值", L"大于", L"小于", L"介于", L"未变化", L"已变化", L"已增加", L"已减少" };
        for (int i = 0; i < 8; i++) SendMessageW(g_scanCombo, CB_ADDSTRING, 0, (LPARAM)scans[i]);
        SendMessage(g_scanCombo, CB_SETCURSEL, 0, 0);

        CreateWindowExW(0, L"STATIC", L"数值:", WS_CHILD | WS_VISIBLE,
            290, 42, 60, 20, h, 0, 0, 0);
        g_valueEdit = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            355, 40, 280, 24, h, (HMENU)IDC_VALUE_EDIT, 0, 0);

        g_firstScan = CreateWindowW(L"BUTTON", L"首次扫描", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            645, 38, 110, 28, h, (HMENU)IDC_FIRST_SCAN, 0, 0);
        g_nextScan = CreateWindowW(L"BUTTON", L"再次扫描", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            760, 38, 110, 28, h, (HMENU)IDC_NEXT_SCAN, 0, 0);

        CreateWindowExW(0, L"STATIC", L"扫描结果:", WS_CHILD | WS_VISIBLE,
            290, 72, 100, 20, h, 0, 0, 0);
        g_resultList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | WS_VSCROLL | WS_HSCROLL,
            290, 92, 300, 190, h, (HMENU)IDC_RESULT_LIST, 0, 0);
        col.cx = 110; col.pszText = (LPWSTR)L"地址"; col.iSubItem = 0;
        ListView_InsertColumn(g_resultList, 0, &col);
        col.cx = 90; col.pszText = (LPWSTR)L"类型"; col.iSubItem = 1;
        ListView_InsertColumn(g_resultList, 1, &col);
        col.cx = 100; col.pszText = (LPWSTR)L"值"; col.iSubItem = 2;
        ListView_InsertColumn(g_resultList, 2, &col);
        ListView_SetExtendedListViewStyle(g_resultList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

        g_addrList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | WS_VSCROLL | WS_HSCROLL,
            600, 92, 340, 190, h, (HMENU)IDC_ADDR_LIST, 0, 0);
        col.cx = 110; col.pszText = (LPWSTR)L"地址"; col.iSubItem = 0;
        ListView_InsertColumn(g_addrList, 0, &col);
        col.cx = 90; col.pszText = (LPWSTR)L"类型"; col.iSubItem = 1;
        ListView_InsertColumn(g_addrList, 1, &col);
        col.cx = 80; col.pszText = (LPWSTR)L"值"; col.iSubItem = 2;
        ListView_InsertColumn(g_addrList, 2, &col);
        col.cx = 50; col.pszText = (LPWSTR)L"锁定"; col.iSubItem = 3;
        ListView_InsertColumn(g_addrList, 3, &col);
        ListView_SetExtendedListViewStyle(g_addrList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

        CreateWindowW(L"BUTTON", L"添加 >>", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            290, 288, 90, 28, h, (HMENU)IDC_ADD_BTN, 0, 0);
        CreateWindowW(L"BUTTON", L"移除", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            600, 288, 90, 28, h, (HMENU)IDC_REMOVE_BTN, 0, 0);
        CreateWindowW(L"BUTTON", L"修改数值", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            700, 288, 110, 28, h, (HMENU)IDC_EDIT_BTN, 0, 0);
        g_lockChk = CreateWindowW(L"BUTTON", L"锁定", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
            820, 292, 110, 24, h, (HMENU)IDC_LOCK_CHK, 0, 0);
        CreateWindowW(L"BUTTON", L"指针扫描", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            290, 322, 120, 28, h, (HMENU)IDC_PTR_BTN, 0, 0);

        g_statusBar = CreateWindowExW(0, STATUSCLASSNAMEW, L"", WS_CHILD | WS_VISIBLE,
            0, 0, 0, 0, h, (HMENU)IDC_STATUS, 0, 0);
        SetStatus(L"就绪");

        RefreshProcessList();
        SetTimer(h, IDC_TIMER, 500, nullptr);
        return 0;
    }
    case WM_COMMAND: {
        switch (LOWORD(w)) {
        case IDC_REFRESH_BTN: RefreshProcessList(); break;
        case IDC_OPEN_BTN: OpenSelectedProcess(); break;
        case IDC_FIRST_SCAN: DoFirstScan(); break;
        case IDC_NEXT_SCAN: DoNextScan(); break;
        case IDC_ADD_BTN: AddSelectedToAddresses(); break;
        case IDC_REMOVE_BTN: RemoveSelectedAddress(); break;
        case IDC_EDIT_BTN: EditSelectedAddressValue(); break;
        case IDC_LOCK_CHK:
            if (HIWORD(w) == BN_CLICKED) ToggleLockSelected();
            break;
        case IDC_PTR_BTN: DoPointerScan(); break;
        }
        return 0;
    }
    case WM_TIMER:
        OnTimer();
        return 0;
    case WM_CLOSE:
        KillTimer(h, IDC_TIMER);
        if (g_app.hProcess) CloseHandle(g_app.hProcess);
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE i, HINSTANCE, LPWSTR, int s) {
    WNDCLASSEXW wc = { 0 };
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = i;
    wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"EditMemClass";
    RegisterClassExW(&wc);
    HWND h = CreateWindowExW(0, L"EditMemClass", L"内存编辑器 EditMem - 类 Cheat Engine 基础版",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 970, 410,
        0, 0, i, 0);
    ShowWindow(h, s);
    UpdateWindow(h);
    MSG msg;
    while (GetMessage(&msg, 0, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}
