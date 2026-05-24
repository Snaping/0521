#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include "FilterRule.h"
#include "MainWindow.h"

class SettingsDialog {
public:
    SettingsDialog();
    ~SettingsDialog();

    bool Show(HWND hParent, HINSTANCE hInstance);
    void Destroy();

    bool IsVisible() const;

private:
    static INT_PTR CALLBACK DialogProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
    INT_PTR HandleMessage(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);

    void OnInitDialog(HWND hDlg);
    void OnCommand(HWND hDlg, WPARAM wParam, LPARAM lParam);
    void OnClose(HWND hDlg);

    void LoadSettingsToControls(HWND hDlg);
    void SaveSettingsFromControls(HWND hDlg);
    void PopulateRulesList(HWND hDlg);
    void UpdateRuleControls(HWND hDlg);
    void AddNewRule(HWND hDlg);
    void RemoveSelectedRule(HWND hDlg);
    void SaveRuleChanges(HWND hDlg);

    HWND hDlg_;
    HINSTANCE hInstance_;
    bool isVisible_;
    std::wstring currentRuleId_;
};
