// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - resource identifiers
// Copyright (c) 2026 Markus Debus
#pragma once

#define IDI_APP                 1

// main window controls
#define IDC_INFO1               1001
#define IDC_INFO2               1002
#define IDC_SUPPORT             1003
#define IDC_FILTER              1004
#define IDC_REFRESH             1005
#define IDC_LOOKUP              1006
#define IDC_WUSEARCH            1007
#define IDC_EXPORT              1008
#define IDC_LIST                1009
#define IDC_DETAILS             1010
#define IDC_STATUS              1011

// lookup window controls
#define IDC_LK_PROMPT           1101
#define IDC_LK_INPUT            1102
#define IDC_LK_LABEL            1103
#define IDC_LK_CATALOG          1104
#define IDC_LK_DEVICEHUNT       1105
#define IDC_LK_REPO             1106
#define IDC_LK_LINUXHW          1107
#define IDC_LK_WEB              1108
#define IDC_LK_COPY             1109
#define IDC_LK_OUTPUT           1110

// busy window controls
#define IDC_BUSY_TEXT           1201
#define IDC_BUSY_PROGRESS       1202
#define IDC_BUSY_HIDE           1203

// about dialog
#define IDC_AB_ICON             1301
#define IDC_AB_LINK1            1302
#define IDC_AB_LINK2            1303
#define IDC_AB_LINK3            1304

// menu commands
#define IDM_EXPORT              2001
#define IDM_EXIT                2002
#define IDM_BACKUP_SEL          2003
#define IDM_BACKUP_ALL          2004
#define IDM_FILTER_ATTENTION    2010
#define IDM_FILTER_PROBLEMS     2011
#define IDM_FILTER_ALL          2012
#define IDM_SHOW_HIDDEN         2013
#define IDM_REFRESH             2014
#define IDM_LANG_AUTO           2049   // "Automatic (Windows language)"
#define IDM_LANG_FIRST          2050   // 2050 + index of the language (up to 2069)
#define IDM_LANG_LAST           2069
#define IDM_LOOKUP              2020
#define IDM_WUSEARCH            2021
#define IDM_WUOPEN              2022
#define IDM_UPDATEDB            2023
#define IDM_DEVMGR              2024
#define IDM_PM_WIZARD           2025
#define IDM_PM_BACKUP           2026
#define IDM_PM_RESTORE          2027
#define IDM_WEBSITE             2030
#define IDM_ABOUT               2031

// context menu (device list)
#define IDM_ON_CATALOG_FULL     2101
#define IDM_ON_CATALOG_SHORT    2102
#define IDM_ON_DEVICEHUNT       2103
#define IDM_ON_REPO             2104
#define IDM_ON_LINUXHW          2105
#define IDM_ON_WEB              2106
#define IDM_ON_ACPIREG          2107
#define IDM_TO_LOOKUP           2110
#define IDM_COPY_HWID           2111
#define IDM_COPY_DETAILS        2112
#define IDM_PROPERTIES          2113

// support menu
#define IDM_SUP_DIRECT          2201
#define IDM_SUP_SEARCH          2202
#define IDM_SUP_BOARD           2203
#define IDM_SUP_COPYSERIAL      2204
#define IDM_SUP_COPYINFO        2205
