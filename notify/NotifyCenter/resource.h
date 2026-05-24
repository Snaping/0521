#pragma once

#define IDI_APP_ICON                    101
#define IDR_MENU_MAIN                   102
#define IDD_SETTINGS_DIALOG             103
#define IDC_SEARCH_EDIT                 104
#define IDC_SEARCH_BUTTON               105
#define IDC_CLEAR_BUTTON                106
#define IDC_EXPORT_BUTTON               107
#define IDC_FILTER_BUTTON               108
#define IDC_SETTINGS_BUTTON             109
#define IDC_NOTIFICATION_LIST           110
#define IDC_APP_FILTER_COMBO            111
#define IDC_TYPE_FILTER_COMBO           112
#define IDC_PRIORITY_FILTER_COMBO       113
#define IDC_DATE_FROM_EDIT              114
#define IDC_DATE_TO_EDIT                115
#define IDC_AGGREGATE_CHECK             116
#define IDC_KEYWORD_EDIT                117
#define IDC_ADD_RULE_BUTTON             118
#define IDC_REMOVE_RULE_BUTTON          119
#define IDC_RULES_LIST                  120
#define IDC_RULE_NAME_EDIT              121
#define IDC_RULE_PATTERN_EDIT           122
#define IDC_RULE_ACTION_COMBO           123
#define IDC_RULE_ENABLE_CHECK           124
#define IDC_APP_GROUP_LIST              125
#define IDC_SAVE_BUTTON                 126
#define IDC_CANCEL_BUTTON               127
#define IDC_EXPORT_JSON_RADIO           128
#define IDC_EXPORT_CSV_RADIO            129
#define IDC_EXPORT_XML_RADIO            130

#define IDM_TRAY_SHOW                   201
#define IDM_TRAY_SETTINGS               202
#define IDM_TRAY_EXIT                   203
#define IDM_FILE_EXPORT                 204
#define IDM_FILE_CLEAR                  205
#define IDM_FILE_EXIT                   206
#define IDM_VIEW_SEARCH                 207
#define IDM_VIEW_FILTER                 208
#define IDM_VIEW_AGGREGATE              209
#define IDM_HELP_ABOUT                  210

#define WM_NOTIFICATION_CAPTURED        (WM_USER + 1)
#define WM_NOTIFICATION_UPDATED         (WM_USER + 2)
#define WM_HOOK_STATUS_CHANGED          (WM_USER + 3)

#define APP_TITLE                       L"Notification Enhancement Center"
#define APP_CLASS_NAME                  L"NotifyCenterMainWindow"
#define NOTIFICATION_PANEL_CLASS        L"NotifyCenterPanel"
