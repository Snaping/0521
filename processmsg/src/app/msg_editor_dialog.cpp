#include "pmi/app.h"

#include <windows.h>
#include <string>

namespace pmi {

static const wchar_t kEditorDlgClassName[] = L"PMI_MsgEditorDlg";
static const int kEditorMsgEditId = 1001;
static const int kEditorWpEditId  = 1002;
static const int kEditorLpEditId  = 1003;
static const int kEditorDataEditId= 1004;
static const int kEditorOkBtnId   = IDOK;
static const int kEditorCancelBtnId = IDCANCEL;

struct EditorResult {
    uint32_t message;
    WPARAM   wparam;
    LPARAM   lparam;
    std::wstring dataStr;
};

static EditorResult g_editorResult{};

static INT_PTR CALLBACK EditorDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_INITDIALOG: {
            HWND hMsg = GetDlgItem(hwnd, kEditorMsgEditId);
            HWND hWp  = GetDlgItem(hwnd, kEditorWpEditId);
            HWND hLp  = GetDlgItem(hwnd, kEditorLpEditId);
            HWND hData= GetDlgItem(hwnd, kEditorDataEditId);
            SetWindowTextW(hMsg, L"1025");
            SetWindowTextW(hWp,  L"0");
            SetWindowTextW(hLp,  L"0");
            SetWindowTextW(hData, L"");
            SetFocus(hMsg);
            return FALSE;
        }
        case WM_COMMAND: {
            if (LOWORD(wp) == kEditorOkBtnId) {
                wchar_t buf[256] = {};
                GetDlgItemTextW(hwnd, kEditorMsgEditId, buf, 256);
                g_editorResult.message = (uint32_t)wcstoul(buf, nullptr, 0);
                GetDlgItemTextW(hwnd, kEditorWpEditId, buf, 256);
                g_editorResult.wparam = (WPARAM)wcstoull(buf, nullptr, 0);
                GetDlgItemTextW(hwnd, kEditorLpEditId, buf, 256);
                g_editorResult.lparam = (LPARAM)wcstoull(buf, nullptr, 0);
                GetDlgItemTextW(hwnd, kEditorDataEditId, buf, 256);
                g_editorResult.dataStr = buf;
                EndDialog(hwnd, 1);
                return TRUE;
            }
            if (LOWORD(wp) == kEditorCancelBtnId) {
                EndDialog(hwnd, 0);
                return TRUE;
            }
            break;
        }
    }
    return FALSE;
}

bool ShowMsgEditorDialog(HWND parent, uint32_t& outMsg, WPARAM& outWp,
                         LPARAM& outLp, std::wstring& outData) {
    g_editorResult = {};
    INT_PTR ret = DialogBoxW(nullptr, MAKEINTRESOURCEW(201), parent, EditorDlgProc);
    if (ret == 1) {
        outMsg = g_editorResult.message;
        outWp  = g_editorResult.wparam;
        outLp  = g_editorResult.lparam;
        outData = g_editorResult.dataStr;
        return true;
    }
    return false;
}

} // namespace pmi
