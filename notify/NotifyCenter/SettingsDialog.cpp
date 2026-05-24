#include "SettingsDialog.h"
#include "resource.h"
#include <commctrl.h>
#include <sstream>

SettingsDialog::SettingsDialog()
    : hDlg_(nullptr)
    , hInstance_(nullptr)
    , isVisible_(false)
{
}

SettingsDialog::~SettingsDialog() {
    Destroy();
}

bool SettingsDialog::Show(HWND hParent, HINSTANCE hInstance) {
    if (isVisible_) {
        SetForegroundWindow(hDlg_);
        return true;
    }

    hInstance_ = hInstance;

    hDlg_ = CreateDialogParam(
        hInstance,
        MAKEINTRESOURCE(IDD_SETTINGS_DIALOG),
        hParent,
        DialogProc,
        reinterpret_cast<LPARAM>(this)
    );

    if (!hDlg_) {
        return false;
    }

    ShowWindow(hDlg_, SW_SHOW);
    isVisible_ = true;
    return true;
}

void SettingsDialog::Destroy() {
    if (hDlg_) {
        DestroyWindow(hDlg_);
        hDlg_ = nullptr;
    }
    isVisible_ = false;
}

bool SettingsDialog::IsVisible() const {
    return isVisible_;
}

INT_PTR CALLBACK SettingsDialog::DialogProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    SettingsDialog* self = nullptr;

    if (uMsg == WM_INITDIALOG) {
        self = reinterpret_cast<SettingsDialog*>(lParam);
        SetWindowLongPtr(hDlg, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hDlg_ = hDlg;
    } else {
        self = reinterpret_cast<SettingsDialog*>(GetWindowLongPtr(hDlg, GWLP_USERDATA));
    }

    if (self) {
        return self->HandleMessage(hDlg, uMsg, wParam, lParam);
    }

    return FALSE;
}

INT_PTR SettingsDialog::HandleMessage(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_INITDIALOG:
        OnInitDialog(hDlg);
        return TRUE;

    case WM_COMMAND:
        OnCommand(hDlg, wParam, lParam);
        return TRUE;

    case WM_CLOSE:
        OnClose(hDlg);
        return TRUE;

    default:
        return FALSE;
    }
}

void SettingsDialog::OnInitDialog(HWND hDlg) {
    hDlg_ = hDlg;

    LoadSettingsToControls(hDlg);
    PopulateRulesList(hDlg);

    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    RECT dlgRect;
    GetWindowRect(hDlg, &dlgRect);
    int dlgWidth = dlgRect.right - dlgRect.left;
    int dlgHeight = dlgRect.bottom - dlgRect.top;
    int x = (screenWidth - dlgWidth) / 2;
    int y = (screenHeight - dlgHeight) / 2;
    SetWindowPos(hDlg, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

void SettingsDialog::OnCommand(HWND hDlg, WPARAM wParam, LPARAM lParam) {
    int controlId = LOWORD(wParam);

    switch (controlId) {
    case IDC_ADD_RULE_BUTTON:
        if (HIWORD(wParam) == BN_CLICKED) {
            AddNewRule(hDlg);
        }
        break;

    case IDC_REMOVE_RULE_BUTTON:
        if (HIWORD(wParam) == BN_CLICKED) {
            RemoveSelectedRule(hDlg);
        }
        break;

    case IDC_SAVE_BUTTON:
        if (HIWORD(wParam) == BN_CLICKED) {
            SaveSettingsFromControls(hDlg);
            SaveRuleChanges(hDlg);
            MainWindow::GetInstance().SaveConfig();
            MainWindow::GetInstance().RefreshNotificationList();
            OnClose(hDlg);
        }
        break;

    case IDC_CANCEL_BUTTON:
        if (HIWORD(wParam) == BN_CLICKED) {
            OnClose(hDlg);
        }
        break;

    case IDC_RULES_LIST:
        if (HIWORD(wParam) == LBN_SELCHANGE) {
            UpdateRuleControls(hDlg);
        }
        break;
    }
}

void SettingsDialog::OnClose(HWND hDlg) {
    isVisible_ = false;
    Destroy();
}

void SettingsDialog::LoadSettingsToControls(HWND hDlg) {
    const AppConfig& config = MainWindow::GetInstance().GetConfig();

    HWND hAggregateCheck = GetDlgItem(hDlg, IDC_AGGREGATE_CHECK);
    SendMessage(hAggregateCheck, BM_SETCHECK, config.enableAggregation ? BST_CHECKED : BST_UNCHECKED, 0);

    HWND hExportJson = GetDlgItem(hDlg, IDC_EXPORT_JSON_RADIO);
    SendMessage(hExportJson, BM_SETCHECK, BST_CHECKED, 0);
}

void SettingsDialog::SaveSettingsFromControls(HWND hDlg) {
    AppConfig& config = MainWindow::GetInstance().GetConfig();

    HWND hAggregateCheck = GetDlgItem(hDlg, IDC_AGGREGATE_CHECK);
    config.enableAggregation = (SendMessage(hAggregateCheck, BM_GETCHECK, 0, 0) == BST_CHECKED);
}

void SettingsDialog::PopulateRulesList(HWND hDlg) {
    HWND hRulesList = GetDlgItem(hDlg, IDC_RULES_LIST);
    SendMessage(hRulesList, LB_RESETCONTENT, 0, 0);

    auto rules = FilterRuleManager::GetInstance().GetAllRules();
    for (const auto& rule : rules) {
        std::wstring display = rule.name;
        if (!rule.isEnabled) {
            display += L" [Disabled]";
        }
        int index = static_cast<int>(SendMessage(hRulesList, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(display.c_str())));
        SendMessage(hRulesList, LB_SETITEMDATA, index, reinterpret_cast<LPARAM>(_wcsdup(rule.id.c_str())));
    }
}

void SettingsDialog::UpdateRuleControls(HWND hDlg) {
    HWND hRulesList = GetDlgItem(hDlg, IDC_RULES_LIST);
    int sel = static_cast<int>(SendMessage(hRulesList, LB_GETCURSEL, 0, 0));

    if (sel == LB_ERR) {
        return;
    }

    wchar_t* ruleId = reinterpret_cast<wchar_t*>(SendMessage(hRulesList, LB_GETITEMDATA, sel, 0));
    if (ruleId) {
        currentRuleId_ = ruleId;

        FilterRuleItem* rule = FilterRuleManager::GetInstance().GetRule(currentRuleId_);
        if (rule) {
            SetDlgItemText(hDlg, IDC_RULE_NAME_EDIT, rule->name.c_str());
            SetDlgItemText(hDlg, IDC_RULE_PATTERN_EDIT, rule->pattern.c_str());

            HWND hActionCombo = GetDlgItem(hDlg, IDC_RULE_ACTION_COMBO);
            SendMessage(hActionCombo, CB_SETCURSEL, static_cast<WPARAM>(rule->action), 0);

            HWND hEnableCheck = GetDlgItem(hDlg, IDC_RULE_ENABLE_CHECK);
            SendMessage(hEnableCheck, BM_SETCHECK, rule->isEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
        }
    }
}

void SettingsDialog::AddNewRule(HWND hDlg) {
    FilterRuleItem newRule;
    newRule.name = L"New Rule";
    newRule.isEnabled = true;
    newRule.action = FilterAction::Allow;
    newRule.condition = FilterCondition::AppName;
    newRule.pattern = L"";
    newRule.useRegex = false;
    newRule.priority = 0;

    FilterRuleManager::GetInstance().AddRule(newRule);
    PopulateRulesList(hDlg);

    HWND hRulesList = GetDlgItem(hDlg, IDC_RULES_LIST);
    int count = static_cast<int>(SendMessage(hRulesList, LB_GETCOUNT, 0, 0));
    if (count > 0) {
        SendMessage(hRulesList, LB_SETCURSEL, count - 1, 0);
        UpdateRuleControls(hDlg);
    }
}

void SettingsDialog::RemoveSelectedRule(HWND hDlg) {
    HWND hRulesList = GetDlgItem(hDlg, IDC_RULES_LIST);
    int sel = static_cast<int>(SendMessage(hRulesList, LB_GETCURSEL, 0, 0));

    if (sel == LB_ERR) {
        return;
    }

    int result = MessageBox(hDlg, L"Are you sure you want to delete this rule?", L"Confirm Delete",
        MB_YESNO | MB_ICONQUESTION);

    if (result == IDYES) {
        wchar_t* ruleId = reinterpret_cast<wchar_t*>(SendMessage(hRulesList, LB_GETITEMDATA, sel, 0));
        if (ruleId) {
            FilterRuleManager::GetInstance().RemoveRule(ruleId);
            PopulateRulesList(hDlg);

            SetDlgItemText(hDlg, IDC_RULE_NAME_EDIT, L"");
            SetDlgItemText(hDlg, IDC_RULE_PATTERN_EDIT, L"");
            currentRuleId_.clear();
        }
    }
}

void SettingsDialog::SaveRuleChanges(HWND hDlg) {
    if (currentRuleId_.empty()) {
        return;
    }

    FilterRuleItem* rule = FilterRuleManager::GetInstance().GetRule(currentRuleId_);
    if (!rule) {
        return;
    }

    wchar_t name[256] = {};
    GetDlgItemText(hDlg, IDC_RULE_NAME_EDIT, name, 256);
    rule->name = name;

    wchar_t pattern[512] = {};
    GetDlgItemText(hDlg, IDC_RULE_PATTERN_EDIT, pattern, 512);
    rule->pattern = pattern;

    HWND hActionCombo = GetDlgItem(hDlg, IDC_RULE_ACTION_COMBO);
    int actionSel = static_cast<int>(SendMessage(hActionCombo, CB_GETCURSEL, 0, 0));
    if (actionSel != CB_ERR) {
        rule->action = static_cast<FilterAction>(actionSel);
    }

    HWND hEnableCheck = GetDlgItem(hDlg, IDC_RULE_ENABLE_CHECK);
    rule->isEnabled = (SendMessage(hEnableCheck, BM_GETCHECK, 0, 0) == BST_CHECKED);

    PopulateRulesList(hDlg);
}
