// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - main program (GUI and command line)
// Copyright (c) 2026 Markus Debus
#include "common.h"
#include "resource.h"
#include "lang.h"
#include "iddb.h"
#include "hwid.h"
#include "devices.h"
#include "sysinfo.h"
#include "online.h"
#include "report.h"
#include "drvbackup.h"
#include "printmig.h"
#include <shobjidl.h>
#include <objbase.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <setupapi.h>
#include <uxtheme.h>
#include <windowsx.h>
#include <algorithm>
#include <memory>

namespace {

// ---------------------------------------------------------------------------
// state
// ---------------------------------------------------------------------------
HINSTANCE g_hInst;
HWND g_hMain, g_hInfo1, g_hInfo2, g_hSupport, g_hFilter, g_hRefresh, g_hLookupBtn, g_hWuBtn, g_hExportBtn;
HWND g_hList, g_hDetails, g_hStatus;
HWND g_hLk, g_hLkPrompt, g_hLkInput, g_hLkLabel, g_hLkOutput;
HWND g_hLkButtons[6];
HFONT g_font, g_fontMono;
HACCEL g_accel;
UINT g_dpi = 96;

std::vector<DeviceInfo> g_devices;
std::vector<int> g_view;
SystemInfo g_sys;
SupportTarget g_support;
int g_filter = 0;               // 0 attention, 1 problems, 2 all
bool g_showHidden = false;
bool g_langAuto = true;        // language follows Windows (no setting, no /lang:xx)
int g_sortCol = -1;
bool g_sortAsc = true;
float g_split = 0.58f;
bool g_dragSplit = false;
RECT g_splitRect{};

std::wstring g_startLookup;      // /lookup <IDs>: open the lookup window at start
bool g_startLookupWanted = false;

std::vector<WuDriver> g_wu;
bool g_wuRunning = false, g_wuDone = false;
bool g_dbRunning = false;
bool g_backupRunning = false;
bool g_pmRunning = false;
std::wstring g_lastBackupDir;
std::wstring g_backupStatus;

HWND g_hBusy, g_hBusyText, g_hBusyProgress, g_hBusyBtn;

SP_CLASSIMAGELIST_DATA g_classImages{};
bool g_haveClassImages = false;

const UINT WM_APP_WUDONE = WM_APP + 1;
const UINT WM_APP_DBDONE = WM_APP + 2;
const UINT WM_APP_REFRESH = WM_APP + 3;
const UINT WM_APP_BACKUPPROGRESS = WM_APP + 4;
const UINT WM_APP_BACKUPDONE = WM_APP + 5;
const UINT WM_APP_PRINTDONE = WM_APP + 6;

const wchar_t* kMainClass = L"UnknownDevicesNGMain";
const wchar_t* kLookupClass = L"UnknownDevicesNGLookup";
const wchar_t* kBusyClass = L"UnknownDevicesNGBusy";

int Sc(int v) { return MulDiv(v, (int)g_dpi, 96); }

// width of a single-line text in pixels ('&' marks a mnemonic and is not counted)
int TextWidth(HFONT font, const std::wstring& s, bool prefix = true)
{
    HDC dc = GetDC(g_hMain);
    HGDIOBJ old = SelectObject(dc, font ? font : g_font);
    RECT r{ 0, 0, 0, 0 };
    DrawTextW(dc, s.c_str(), -1, &r, DT_CALCRECT | DT_SINGLELINE | (prefix ? 0 : DT_NOPREFIX));
    SelectObject(dc, old);
    ReleaseDC(g_hMain, dc);
    return r.right - r.left;
}

// height of a word-wrapped text with the given width
int TextHeight(HFONT font, const std::wstring& s, int width)
{
    HDC dc = GetDC(g_hMain);
    HGDIOBJ old = SelectObject(dc, font ? font : g_font);
    RECT r{ 0, 0, width, 0 };
    DrawTextW(dc, s.c_str(), -1, &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(dc, old);
    ReleaseDC(g_hMain, dc);
    return r.bottom - r.top;
}

int LineHeight(HFONT font)
{
    HDC dc = GetDC(g_hMain);
    HGDIOBJ old = SelectObject(dc, font ? font : g_font);
    TEXTMETRICW tm{};
    GetTextMetricsW(dc, &tm);
    SelectObject(dc, old);
    ReleaseDC(g_hMain, dc);
    return tm.tmHeight;
}


UINT WindowDpi(HWND h)
{
    typedef UINT(WINAPI * PGetDpiForWindow)(HWND);
    static PGetDpiForWindow fn = (PGetDpiForWindow)(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow");
    if (fn && h) { UINT d = fn(h); if (d) return d; }
    HDC dc = GetDC(nullptr);
    UINT d = (UINT)GetDeviceCaps(dc, LOGPIXELSX);
    ReleaseDC(nullptr, dc);
    return d ? d : 96;
}

// ---------------------------------------------------------------------------
// fonts
// ---------------------------------------------------------------------------
void CreateFonts()
{
    if (g_font) DeleteObject(g_font);
    if (g_fontMono) DeleteObject(g_fontMono);
    NONCLIENTMETRICSW ncm{};
    ncm.cbSize = sizeof(ncm);
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
    HDC dc = GetDC(nullptr);
    int sysDpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(nullptr, dc);
    LOGFONTW lf = ncm.lfMessageFont;
    lf.lfHeight = MulDiv(lf.lfHeight, (int)g_dpi, sysDpi ? sysDpi : 96);
    g_font = CreateFontIndirectW(&lf);
    LOGFONTW mono{};
    mono.lfHeight = lf.lfHeight;
    mono.lfCharSet = DEFAULT_CHARSET;
    mono.lfQuality = CLEARTYPE_QUALITY;
    wcscpy_s(mono.lfFaceName, L"Consolas");
    g_fontMono = CreateFontIndirectW(&mono);
}

BOOL CALLBACK SetFontProc(HWND h, LPARAM)
{
    int id = GetDlgCtrlID(h);
    HFONT f = (id == IDC_DETAILS || id == IDC_LK_OUTPUT || id == IDC_LK_INPUT) ? g_fontMono : g_font;
    SendMessageW(h, WM_SETFONT, (WPARAM)f, TRUE);
    return TRUE;
}

// ---------------------------------------------------------------------------
// helpers
// ---------------------------------------------------------------------------
HWND MakeButton(HWND parent, int id, const wchar_t* text)
{
    return CreateWindowExW(0, WC_BUTTONW, text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                           0, 0, 10, 10, parent, (HMENU)(INT_PTR)id, g_hInst, nullptr);
}

void Msg(HWND owner, const std::wstring& text, UINT icon = MB_ICONINFORMATION)
{
    MessageBoxW(owner, text.c_str(), FSB_APP_NAME, MB_OK | icon);
}

DeviceInfo* SelectedDevice()
{
    int sel = ListView_GetNextItem(g_hList, -1, LVNI_SELECTED);
    if (sel < 0) return nullptr;
    LVITEMW it{};
    it.mask = LVIF_PARAM;
    it.iItem = sel;
    if (!ListView_GetItem(g_hList, &it)) return nullptr;
    int idx = (int)it.lParam;
    if (idx < 0 || idx >= (int)g_devices.size()) return nullptr;
    return &g_devices[(size_t)idx];
}

std::wstring ColumnText(const DeviceInfo& d, int col)
{
    switch (col) {
    case 0: return d.DisplayName();
    case 1: return d.StatusText();
    case 2: return d.className;
    case 3: return d.decoded.BestName();
    case 4: return d.PrimaryId();
    case 5: return d.driverProvider;
    case 6: return d.driverVersion;
    case 7: return d.driverDate;
    }
    return L"";
}

int ClassImage(const DeviceInfo& d)
{
    if (!g_haveClassImages) return -1;
    static const GUID kUnknown = { 0x4d36e97e, 0xe325, 0x11ce, { 0xbf, 0xc1, 0x08, 0x00, 0x2b, 0xe1, 0x03, 0x18 } };
    int idx = 0;
    GUID g = d.hasClassGuid ? d.classGuid : kUnknown;
    if (!SetupDiGetClassImageIndex(&g_classImages, &g, &idx))
        SetupDiGetClassImageIndex(&g_classImages, &kUnknown, &idx);
    return idx;
}

// ---------------------------------------------------------------------------
// main window content
// ---------------------------------------------------------------------------
void UpdateStatusBar()
{
    int shown = (int)g_view.size(), problems = 0, generic = 0;
    for (auto& d : g_devices) {
        if (d.state == DevState::Problem) ++problems;
        else if (d.state == DevState::Generic) ++generic;
    }
    std::wstring p0 = TF(S::SB_Counts, shown, problems, generic);
    std::wstring p1 = TF(S::SB_Db, g_db.pciInfo.version.empty() ? L"-" : g_db.pciInfo.version.c_str(),
                         g_db.usbInfo.version.empty() ? L"-" : g_db.usbInfo.version.c_str());
    std::wstring p2;
    if (g_wuRunning) p2 = T(S::SB_WuRunning);
    else if (g_wuDone) p2 = TF(S::SB_WuDone, (int)g_wu.size());
    else if (g_dbRunning) p2 = T(S::SB_DbUpdating);
    if (g_backupRunning) p2 = g_backupStatus;
    if (g_pmRunning) p2 = T(S::SB_PmRunning);
    SendMessageW(g_hStatus, SB_SETTEXTW, 0, (LPARAM)p0.c_str());
    SendMessageW(g_hStatus, SB_SETTEXTW, 1, (LPARAM)p1.c_str());
    SendMessageW(g_hStatus, SB_SETTEXTW, 2, (LPARAM)p2.c_str());
}

void ShowDetails()
{
    DeviceInfo* d = SelectedDevice();
    std::wstring text;
    if (d) text = DeviceDetails(*d, g_support.vendorDisplay);
    else if (g_view.empty() && g_filter != 2) text = T(S::R_None);
    else text = T(S::DT_Select);
    SetWindowTextW(g_hDetails, text.c_str());
}

void SortView()
{
    if (g_sortCol < 0) return;
    std::stable_sort(g_view.begin(), g_view.end(), [](int a, int b) {
        std::wstring ta = ColumnText(g_devices[(size_t)a], g_sortCol), tb = ColumnText(g_devices[(size_t)b], g_sortCol);
        int c = _wcsicmp(ta.c_str(), tb.c_str());
        return g_sortAsc ? c < 0 : c > 0;
    });
}

void FillList()
{
    std::wstring selectedId;
    if (DeviceInfo* d = SelectedDevice()) selectedId = d->instanceId;

    g_view.clear();
    for (size_t i = 0; i < g_devices.size(); ++i) {
        const DeviceInfo& d = g_devices[i];
        bool show = g_filter == 2 ? true : g_filter == 1 ? d.state == DevState::Problem : d.NeedsAttention();
        if (show) g_view.push_back((int)i);
    }
    SortView();

    SendMessageW(g_hList, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g_hList);
    int selIndex = 0;
    for (size_t row = 0; row < g_view.size(); ++row) {
        const DeviceInfo& d = g_devices[(size_t)g_view[row]];
        std::wstring name = ColumnText(d, 0);
        LVITEMW it{};
        it.mask = LVIF_TEXT | LVIF_PARAM | (g_haveClassImages ? LVIF_IMAGE : 0);
        it.iItem = (int)row;
        it.pszText = const_cast<wchar_t*>(name.c_str());
        it.lParam = g_view[row];
        it.iImage = ClassImage(d);
        int pos = ListView_InsertItem(g_hList, &it);
        for (int c = 1; c < 8; ++c) {
            std::wstring t = ColumnText(d, c);
            ListView_SetItemText(g_hList, pos, c, const_cast<wchar_t*>(t.c_str()));
        }
        if (!selectedId.empty() && d.instanceId == selectedId) selIndex = (int)row;
    }
    if (!g_view.empty()) {
        ListView_SetItemState(g_hList, selIndex, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(g_hList, selIndex, FALSE);
    }
    SendMessageW(g_hList, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_hList, nullptr, TRUE);
    ShowDetails();
    UpdateStatusBar();
}

int ApplyWuMatches()
{
    int matched = 0;
    for (auto& d : g_devices) {
        d.wuOffers.clear();
        for (auto& w : g_wu) {
            if (w.hardwareId.empty()) continue;
            bool hit = false;
            for (auto& id : d.hardwareIds) if (util::EqualsI(id, w.hardwareId)) hit = true;
            for (auto& id : d.compatibleIds) if (util::EqualsI(id, w.hardwareId)) hit = true;
            if (hit) {
                std::wstring s = w.title.empty() ? w.model : w.title;
                if (!w.provider.empty() || !w.date.empty()) s += L"  (" + w.provider + (w.date.empty() ? L"" : L", " + w.date) + L")";
                d.wuOffers.push_back(s);
            }
        }
        if (!d.wuOffers.empty()) ++matched;
    }
    return matched;
}

void RefreshDevices()
{
    HCURSOR old = SetCursor(LoadCursor(nullptr, IDC_WAIT));
    SendMessageW(g_hStatus, SB_SETTEXTW, 0, (LPARAM)T(S::SB_Scanning));
    g_devices = EnumerateDevices(g_showHidden);
    ApplyWuMatches();
    FillList();
    SetCursor(old);
}

void UpdateSystemInfo()
{
    g_sys = ReadSystemInfo();
    g_support = GetSupportTarget(g_sys);
    SetWindowTextW(g_hInfo1, g_sys.ComputerLine().c_str());
    SetWindowTextW(g_hInfo2, g_sys.BoardLine().c_str());
}

// ---------------------------------------------------------------------------
// menus
// ---------------------------------------------------------------------------
HMENU BuildMainMenu()
{
    HMENU bar = CreateMenu();
    HMENU file = CreatePopupMenu();
    AppendMenuW(file, MF_STRING, IDM_EXPORT, T(S::M_Export));
    AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(file, MF_STRING, IDM_BACKUP_SEL, T(S::M_BackupSelected));
    AppendMenuW(file, MF_STRING, IDM_BACKUP_ALL, T(S::M_BackupAll));
    AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(file, MF_STRING, IDM_EXIT, T(S::M_Exit));
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)file, T(S::M_File));

    HMENU view = CreatePopupMenu();
    AppendMenuW(view, MF_STRING, IDM_FILTER_ATTENTION, T(S::M_FilterAttention));
    AppendMenuW(view, MF_STRING, IDM_FILTER_PROBLEMS, T(S::M_FilterProblems));
    AppendMenuW(view, MF_STRING, IDM_FILTER_ALL, T(S::M_FilterAll));
    CheckMenuRadioItem(view, IDM_FILTER_ATTENTION, IDM_FILTER_ALL, IDM_FILTER_ATTENTION + g_filter, MF_BYCOMMAND);
    AppendMenuW(view, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(view, MF_STRING | (g_showHidden ? MF_CHECKED : 0), IDM_SHOW_HIDDEN, T(S::M_ShowHidden));
    AppendMenuW(view, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(view, MF_STRING, IDM_REFRESH, T(S::M_Refresh));
    AppendMenuW(view, MF_SEPARATOR, 0, nullptr);
    HMENU lang = CreatePopupMenu();
    int langCount = 0;
    const LangInfo* langs = GetLanguages(langCount);
    AppendMenuW(lang, MF_STRING, IDM_LANG_AUTO, T(S::M_LangAuto));
    AppendMenuW(lang, MF_SEPARATOR, 0, nullptr);
    int checkedId = IDM_LANG_AUTO;   // a language is only marked if it was chosen explicitly
    for (int i = 0; i < langCount; ++i) {
        AppendMenuW(lang, MF_STRING, IDM_LANG_FIRST + i, langs[i].nativeName);
        if (!g_langAuto && langs[i].id == GetLanguage()) checkedId = IDM_LANG_FIRST + i;
    }
    CheckMenuRadioItem(lang, IDM_LANG_AUTO, IDM_LANG_FIRST + langCount - 1, checkedId, MF_BYCOMMAND);
    AppendMenuW(view, MF_POPUP, (UINT_PTR)lang, T(S::M_Language));
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)view, T(S::M_View));

    HMENU tools = CreatePopupMenu();
    AppendMenuW(tools, MF_STRING, IDM_LOOKUP, T(S::M_Lookup));
    AppendMenuW(tools, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(tools, MF_STRING, IDM_WUSEARCH, T(S::M_WuSearch));
    AppendMenuW(tools, MF_STRING, IDM_WUOPEN, T(S::M_WuOpen));
    AppendMenuW(tools, MF_SEPARATOR, 0, nullptr);
    HMENU pm = CreatePopupMenu();
    AppendMenuW(pm, MF_STRING, IDM_PM_WIZARD, T(S::M_PmWizard));
    AppendMenuW(pm, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(pm, MF_STRING, IDM_PM_BACKUP, T(S::M_PmBackup));
    AppendMenuW(pm, MF_STRING, IDM_PM_RESTORE, T(S::M_PmRestore));
    AppendMenuW(tools, MF_POPUP, (UINT_PTR)pm, T(S::M_PrintMig));
    AppendMenuW(tools, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(tools, MF_STRING, IDM_UPDATEDB, T(S::M_UpdateDb));
    AppendMenuW(tools, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(tools, MF_STRING, IDM_DEVMGR, T(S::M_DevMgr));
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)tools, T(S::M_Tools));

    HMENU help = CreatePopupMenu();
    AppendMenuW(help, MF_STRING, IDM_WEBSITE, T(S::M_Website));
    AppendMenuW(help, MF_STRING, IDM_ABOUT, T(S::M_About));
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)help, T(S::M_Help));
    return bar;
}

void ShowSupportMenu()
{
    HMENU m = CreatePopupMenu();
    std::wstring vendor = g_support.vendorDisplay.empty() ? L"?" : g_support.vendorDisplay;
    std::wstring model = util::Trim(g_sys.SupportVendor() + L" " + g_sys.SupportModel());
    if (!g_support.directUrl.empty())
        AppendMenuW(m, MF_STRING, IDM_SUP_DIRECT, TF(S::P_SupportDirect, vendor.c_str()).c_str());
    if (!g_support.searchUrl.empty())
        AppendMenuW(m, MF_STRING, IDM_SUP_SEARCH, TF(S::P_SupportSearch, model.c_str()).c_str());
    if (!g_support.boardSearchUrl.empty() && !g_sys.useBoard)
        AppendMenuW(m, MF_STRING, IDM_SUP_BOARD,
                    TF(S::P_SupportBoard, util::Trim(g_sys.boardVendor + L" " + g_sys.boardProduct).c_str()).c_str());
    if (GetMenuItemCount(m) > 0) AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING | (g_sys.Serial().empty() ? MF_GRAYED : 0), IDM_SUP_COPYSERIAL, T(S::P_CopySerial));
    AppendMenuW(m, MF_STRING, IDM_SUP_COPYINFO, T(S::P_CopySysInfo));
    RECT rc;
    GetWindowRect(g_hSupport, &rc);
    TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON, rc.left, rc.bottom, 0, g_hMain, nullptr);
    DestroyMenu(m);
}

void ShowListContextMenu(int x, int y)
{
    DeviceInfo* d = SelectedDevice();
    if (!d) return;
    if (x == -1 && y == -1) {
        int sel = ListView_GetNextItem(g_hList, -1, LVNI_SELECTED);
        RECT rc{};
        ListView_GetItemRect(g_hList, sel, &rc, LVIR_LABEL);
        POINT pt{ rc.left, rc.bottom };
        ClientToScreen(g_hList, &pt);
        x = pt.x; y = pt.y;
    }
    const DecodedId& id = d->decoded;
    auto flag = [&](Lookup l) { return (UINT)(MF_STRING | (LookupAvailable(id, l) ? 0 : MF_GRAYED)); };
    HMENU online = CreatePopupMenu();
    AppendMenuW(online, flag(Lookup::CatalogFull), IDM_ON_CATALOG_FULL, T(S::P_CatalogFull));
    AppendMenuW(online, flag(Lookup::CatalogShort), IDM_ON_CATALOG_SHORT, T(S::P_CatalogShort));
    AppendMenuW(online, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(online, flag(Lookup::DeviceHunt), IDM_ON_DEVICEHUNT, T(S::P_DeviceHunt));
    AppendMenuW(online, flag(Lookup::IdRepository), IDM_ON_REPO, T(S::P_IdRepo));
    AppendMenuW(online, flag(Lookup::LinuxHardware), IDM_ON_LINUXHW, T(S::P_LinuxHw));
    if (LookupAvailable(id, Lookup::AcpiRegistry))
        AppendMenuW(online, MF_STRING, IDM_ON_ACPIREG, T(S::P_AcpiRegistry));
    AppendMenuW(online, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(online, flag(Lookup::WebSearch), IDM_ON_WEB, T(S::P_WebSearch));

    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_POPUP, (UINT_PTR)online, T(S::P_Online));
    AppendMenuW(m, MF_STRING, IDM_TO_LOOKUP, T(S::P_ToLookup));
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, IDM_COPY_HWID, T(S::P_CopyHwId));
    AppendMenuW(m, MF_STRING, IDM_COPY_DETAILS, T(S::P_CopyDetails));
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING | (d->driverInf.empty() ? MF_GRAYED : 0), IDM_BACKUP_SEL, T(S::P_Backup));
    AppendMenuW(m, MF_STRING | (d->present ? 0 : MF_GRAYED), IDM_PROPERTIES, T(S::P_Properties));
    TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON, x, y, 0, g_hMain, nullptr);
    DestroyMenu(m);   // also destroys the sub menu
}

// ---------------------------------------------------------------------------
// lookup window
// ---------------------------------------------------------------------------
void LookupLayout()
{
    if (!g_hLk) return;
    RECT rc;
    GetClientRect(g_hLk, &rc);
    int m = Sc(10), btnH = Sc(28), gap = Sc(6);
    int w = rc.right - 2 * m;
    int y = m;
    MoveWindow(g_hLkPrompt, m, y, w, Sc(36), TRUE);
    y += Sc(38);
    MoveWindow(g_hLkInput, m, y, w, Sc(90), TRUE);
    y += Sc(90) + gap;
    MoveWindow(g_hLkLabel, m, y, w, Sc(20), TRUE);
    y += Sc(22);
    int x = m;
    int bw[6] = { Sc(130), Sc(110), Sc(120), Sc(125), Sc(100), Sc(150) };
    for (int i = 0; i < 6; ++i) {
        wchar_t t[200];
        GetWindowTextW(g_hLkButtons[i], t, 200);
        bw[i] = std::max(bw[i], TextWidth(g_font, t) + Sc(24));
    }
    for (int i = 0; i < 6; ++i) {
        if (i == 5) x = std::max(x, (int)rc.right - m - bw[5]);
        MoveWindow(g_hLkButtons[i], x, y, bw[i], btnH, TRUE);
        x += bw[i] + gap;
    }
    y += btnH + gap;
    MoveWindow(g_hLkOutput, m, y, w, std::max(Sc(60), (int)rc.bottom - y - m), TRUE);
}

void LookupApplyLanguage()
{
    if (!g_hLk) return;
    SetWindowTextW(g_hLk, T(S::L_Title));
    SetWindowTextW(g_hLkPrompt, T(S::L_Prompt));
    SetWindowTextW(g_hLkLabel, T(S::L_OnlineFor));
    const wchar_t* texts[6] = { T(S::L_Catalog), L"DeviceHunt", T(S::L_IdRepo), L"Linux Hardware", T(S::P_WebSearch), T(S::L_Copy) };
    for (int i = 0; i < 6; ++i) SetWindowTextW(g_hLkButtons[i], texts[i]);
}

void LookupDecode()
{
    int len = GetWindowTextLengthW(g_hLkInput);
    std::wstring text((size_t)len + 1, L'\0');
    GetWindowTextW(g_hLkInput, &text[0], len + 1);
    text.resize((size_t)len);
    SetWindowTextW(g_hLkOutput, DecodeText(text).c_str());
}

std::wstring LookupCurrentLine()
{
    int line = (int)SendMessageW(g_hLkInput, EM_LINEFROMCHAR, (WPARAM)-1, 0);
    int count = (int)SendMessageW(g_hLkInput, EM_GETLINECOUNT, 0, 0);
    auto getLine = [](int i) {
        wchar_t buf[1024];
        *(WORD*)buf = 1023;
        int n = (int)SendMessageW(g_hLkInput, EM_GETLINE, (WPARAM)i, (LPARAM)buf);
        return util::Trim(std::wstring(buf, (size_t)std::max(0, n)));
    };
    std::wstring s = getLine(line);
    for (int i = 0; s.empty() && i < count; ++i) s = getLine(i);
    return s;
}

void LookupOnline(Lookup what)
{
    std::wstring line = LookupCurrentLine();
    if (line.empty()) return;
    DecodedId d = DecodeId(line);
    if (!LookupAvailable(d, what)) { Msg(g_hLk, T(S::L_NoOnline)); return; }
    util::OpenUrl(LookupUrl(d, what));
}

LRESULT CALLBACK LookupProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE: {
        g_hLk = h;
        g_hLkPrompt = CreateWindowExW(0, WC_STATICW, L"", WS_CHILD | WS_VISIBLE | SS_NOPREFIX, 0, 0, 10, 10, h, (HMENU)IDC_LK_PROMPT, g_hInst, nullptr);
        g_hLkInput = CreateWindowExW(WS_EX_CLIENTEDGE, WC_EDITW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE |
                                     ES_AUTOVSCROLL | ES_WANTRETURN, 0, 0, 10, 10, h, (HMENU)IDC_LK_INPUT, g_hInst, nullptr);
        g_hLkLabel = CreateWindowExW(0, WC_STATICW, L"", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, h, (HMENU)IDC_LK_LABEL, g_hInst, nullptr);
        int ids[6] = { IDC_LK_CATALOG, IDC_LK_DEVICEHUNT, IDC_LK_REPO, IDC_LK_LINUXHW, IDC_LK_WEB, IDC_LK_COPY };
        for (int i = 0; i < 6; ++i) g_hLkButtons[i] = MakeButton(h, ids[i], L"");
        g_hLkOutput = CreateWindowExW(WS_EX_CLIENTEDGE, WC_EDITW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL |
                                      ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL, 0, 0, 10, 10, h,
                                      (HMENU)IDC_LK_OUTPUT, g_hInst, nullptr);
        SendMessageW(g_hLkOutput, EM_SETLIMITTEXT, 0, 0);
        EnumChildWindows(h, SetFontProc, 0);
        LookupApplyLanguage();
        return 0;
    }
    case WM_SIZE:
        LookupLayout();
        return 0;
    case WM_GETMINMAXINFO: {
        auto* mm = (MINMAXINFO*)lp;
        mm->ptMinTrackSize.x = Sc(800);
        mm->ptMinTrackSize.y = Sc(380);
        return 0;
    }
    case WM_DPICHANGED: {
        RECT* r = (RECT*)lp;
        SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        EnumChildWindows(h, SetFontProc, 0);
        LookupLayout();
        return 0;
    }
    case WM_CTLCOLORSTATIC:
        if ((HWND)lp == g_hLkOutput) {
            SetBkColor((HDC)wp, GetSysColor(COLOR_WINDOW));
            return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
        }
        break;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_LK_INPUT:
            if (HIWORD(wp) == EN_CHANGE) LookupDecode();
            return 0;
        case IDC_LK_CATALOG: LookupOnline(Lookup::CatalogFull); return 0;
        case IDC_LK_DEVICEHUNT: LookupOnline(Lookup::DeviceHunt); return 0;
        case IDC_LK_REPO: LookupOnline(Lookup::IdRepository); return 0;
        case IDC_LK_LINUXHW: LookupOnline(Lookup::LinuxHardware); return 0;
        case IDC_LK_WEB: LookupOnline(Lookup::WebSearch); return 0;
        case IDC_LK_COPY: {
            int len = GetWindowTextLengthW(g_hLkOutput);
            std::wstring t((size_t)len + 1, L'\0');
            GetWindowTextW(g_hLkOutput, &t[0], len + 1);
            t.resize((size_t)len);
            util::CopyToClipboard(h, t);
            return 0;
        }
        }
        break;
    case WM_CLOSE:
        ShowWindow(h, SW_HIDE);
        return 0;
    case WM_DESTROY:
        g_hLk = nullptr;
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

void OpenLookup(const std::wstring& text)
{
    if (!g_hLk) {
        RECT rc;
        GetWindowRect(g_hMain, &rc);
        CreateWindowExW(0, kLookupClass, T(S::L_Title), WS_OVERLAPPEDWINDOW, rc.left + Sc(60), rc.top + Sc(60),
                        Sc(900), Sc(640), g_hMain, nullptr, g_hInst, nullptr);
    }
    if (!g_hLk) return;
    // EN_CHANGE is not sent to multi-line edits for WM_SETTEXT, so decode explicitly
    if (!text.empty()) SetWindowTextW(g_hLkInput, text.c_str());
    LookupDecode();
    ShowWindow(g_hLk, SW_SHOW);
    SetForegroundWindow(g_hLk);
    SetFocus(g_hLkInput);
    SendMessageW(g_hLkInput, EM_SETSEL, 0, -1);
}

// ---------------------------------------------------------------------------
// busy window (non-modal "please wait" with progress)
// ---------------------------------------------------------------------------
bool AnyRunning() { return g_wuRunning || g_dbRunning || g_backupRunning || g_pmRunning; }

void BusyLayout()
{
    RECT rc;
    GetClientRect(g_hBusy, &rc);
    int m = Sc(14);
    int w = rc.right - 2 * m;
    MoveWindow(g_hBusyText, m, m, w, Sc(70), TRUE);
    MoveWindow(g_hBusyProgress, m, m + Sc(78), w, Sc(18), TRUE);
    MoveWindow(g_hBusyBtn, rc.right - m - Sc(210), rc.bottom - m - Sc(28), Sc(210), Sc(28), TRUE);
}

LRESULT CALLBACK BusyProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE:
        g_hBusy = h;
        g_hBusyText = CreateWindowExW(0, WC_STATICW, L"", WS_CHILD | WS_VISIBLE | SS_NOPREFIX, 0, 0, 10, 10, h,
                                      (HMENU)IDC_BUSY_TEXT, g_hInst, nullptr);
        g_hBusyProgress = CreateWindowExW(0, PROGRESS_CLASSW, L"", WS_CHILD | WS_VISIBLE | PBS_MARQUEE, 0, 0, 10, 10, h,
                                          (HMENU)IDC_BUSY_PROGRESS, g_hInst, nullptr);
        g_hBusyBtn = MakeButton(h, IDC_BUSY_HIDE, T(S::BW_Background));
        EnumChildWindows(h, SetFontProc, 0);
        BusyLayout();
        return 0;
    case WM_COMMAND:
        if (LOWORD(wp) == IDC_BUSY_HIDE) ShowWindow(h, SW_HIDE);
        return 0;
    case WM_CLOSE:
        ShowWindow(h, SW_HIDE);
        return 0;
    case WM_DESTROY:
        g_hBusy = nullptr;
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

void SetBusyMarquee(bool marquee)
{
    LONG_PTR style = GetWindowLongPtrW(g_hBusyProgress, GWL_STYLE);
    bool isMarquee = (style & PBS_MARQUEE) != 0;
    if (marquee != isMarquee) {
        SetWindowLongPtrW(g_hBusyProgress, GWL_STYLE, marquee ? (style | PBS_MARQUEE) : (style & ~(LONG_PTR)PBS_MARQUEE));
        SetWindowPos(g_hBusyProgress, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
    SendMessageW(g_hBusyProgress, PBM_SETMARQUEE, marquee ? TRUE : FALSE, 30);
}

void ShowBusy(const std::wstring& text)
{
    if (!g_hBusy) {
        int w = Sc(480), hgt = Sc(200);
        RECT rc;
        GetWindowRect(g_hMain, &rc);
        int x = rc.left + ((rc.right - rc.left) - w) / 2, y = rc.top + ((rc.bottom - rc.top) - hgt) / 2;
        CreateWindowExW(WS_EX_DLGMODALFRAME, kBusyClass, T(S::BW_Title), WS_POPUP | WS_CAPTION | WS_SYSMENU,
                        x, y, w, hgt, g_hMain, nullptr, g_hInst, nullptr);
    }
    if (!g_hBusy) return;
    SetWindowTextW(g_hBusy, T(S::BW_Title));
    SetWindowTextW(g_hBusyBtn, T(S::BW_Background));
    SetWindowTextW(g_hBusyText, text.c_str());
    SetBusyMarquee(true);
    ShowWindow(g_hBusy, SW_SHOWNORMAL);
    UpdateWindow(g_hBusy);
}

void UpdateBusyProgress(const std::wstring& text, int done, int total)
{
    if (!g_hBusy) return;
    SetWindowTextW(g_hBusyText, text.c_str());
    if (total > 0) {
        SetBusyMarquee(false);
        SendMessageW(g_hBusyProgress, PBM_SETRANGE32, 0, total);
        SendMessageW(g_hBusyProgress, PBM_SETPOS, (WPARAM)done, 0);
    }
}

void HideBusy()
{
    if (g_hBusy && IsWindowVisible(g_hBusy)) {
        ShowWindow(g_hBusy, SW_HIDE);
        RedrawWindow(g_hMain, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    }
}

bool PickFolder(HWND owner, std::wstring& out)
{
    IFileOpenDialog* dlg = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_IFileOpenDialog, (void**)&dlg)) || !dlg)
        return false;
    DWORD opts = 0;
    dlg->GetOptions(&opts);
    dlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    dlg->SetTitle(T(S::G_PickFolder));
    if (!g_lastBackupDir.empty()) {
        IShellItem* start = nullptr;
        if (SUCCEEDED(SHCreateItemFromParsingName(g_lastBackupDir.c_str(), nullptr, IID_IShellItem, (void**)&start)) && start) {
            dlg->SetFolder(start);
            start->Release();
        }
    }
    bool ok = false;
    if (SUCCEEDED(dlg->Show(owner))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dlg->GetResult(&item)) && item) {
            PWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path) {
                out = path;
                CoTaskMemFree(path);
                ok = true;
            }
            item->Release();
        }
    }
    dlg->Release();
    return ok;
}

// ---------------------------------------------------------------------------
// actions
// ---------------------------------------------------------------------------
struct WuJob { std::vector<WuDriver> drivers; HRESULT hr = S_OK; };

DWORD WINAPI WuThread(LPVOID)
{
    auto* job = new WuJob;
    job->hr = SearchWindowsUpdateDrivers(job->drivers);
    if (!PostMessageW(g_hMain, WM_APP_WUDONE, 0, (LPARAM)job)) delete job;
    return 0;
}

void StartWuSearch()
{
    if (g_wuRunning) { ShowBusy(T(S::BW_Wu)); return; }
    if (AnyRunning()) { Msg(g_hMain, T(S::G_Busy)); return; }
    g_wuRunning = true;
    EnableWindow(g_hWuBtn, FALSE);
    UpdateStatusBar();
    ShowBusy(T(S::BW_Wu));
    HANDLE t = CreateThread(nullptr, 0, WuThread, nullptr, 0, nullptr);
    if (t) CloseHandle(t);
    else { g_wuRunning = false; EnableWindow(g_hWuBtn, TRUE); HideBusy(); }
}

struct DbJob { std::wstring pci, usb; };

DWORD WINAPI DbThread(LPVOID)
{
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    auto* job = new DbJob;
    DownloadIdDatabases(job->pci, job->usb);
    if (SUCCEEDED(hr)) CoUninitialize();
    if (!PostMessageW(g_hMain, WM_APP_DBDONE, 0, (LPARAM)job)) delete job;
    return 0;
}

void StartDbUpdate()
{
    if (g_dbRunning) { ShowBusy(T(S::BW_Db)); return; }
    if (AnyRunning()) { Msg(g_hMain, T(S::G_Busy)); return; }
    std::wstring ask = TF(S::G_DbAsk, IdDatabase::PreferredSaveDir().c_str());
    if (MessageBoxW(g_hMain, ask.c_str(), FSB_APP_NAME, MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    g_dbRunning = true;
    UpdateStatusBar();
    ShowBusy(T(S::BW_Db));
    HANDLE t = CreateThread(nullptr, 0, DbThread, nullptr, 0, nullptr);
    if (t) CloseHandle(t);
    else { g_dbRunning = false; HideBusy(); }
}

struct BackupJob {
    bool all = false;
    std::vector<DriverPackage> packages;
    std::vector<DeviceInfo> devices;
    std::wstring target;
    SystemInfo si;
    std::vector<std::wstring> collectErrors;
    BackupResult result;
};

struct BackupProgressMsg { int done, total; std::wstring name; };

DWORD WINAPI BackupThread(LPVOID param)
{
    auto* job = (BackupJob*)param;
    if (job->all) job->packages = CollectThirdPartyPackages(job->devices, job->collectErrors);
    if (!job->packages.empty()) {
        job->result = BackupPackages(job->packages, job->target, job->si, [](int done, int total, const std::wstring& name) {
            auto* m = new BackupProgressMsg{ done, total, name };
            if (!PostMessageW(g_hMain, WM_APP_BACKUPPROGRESS, 0, (LPARAM)m)) delete m;
        });
    }
    if (!PostMessageW(g_hMain, WM_APP_BACKUPDONE, 0, (LPARAM)job)) delete job;
    return 0;
}

void StartBackup(BackupJob* job)
{
    g_backupRunning = true;
    g_backupStatus = T(S::BW_Collect);
    UpdateStatusBar();
    ShowBusy(T(S::BW_Collect));
    HANDLE t = CreateThread(nullptr, 0, BackupThread, job, 0, nullptr);
    if (t) CloseHandle(t);
    else { g_backupRunning = false; HideBusy(); delete job; UpdateStatusBar(); }
}

void DoBackupSelected()
{
    if (AnyRunning()) { Msg(g_hMain, T(S::G_Busy)); return; }
    DeviceInfo* d = SelectedDevice();
    if (!d || d->driverInf.empty()) { Msg(g_hMain, T(S::G_NoDriver)); return; }
    DriverPackage pkg;
    std::wstring err;
    HCURSOR old = SetCursor(LoadCursor(nullptr, IDC_WAIT));
    bool ok = PackageForDevice(*d, pkg, err);
    SetCursor(old);
    if (!ok) { Msg(g_hMain, TF(S::G_BackupFailed, err.c_str()), MB_ICONWARNING); return; }
    if (pkg.inbox &&
        MessageBoxW(g_hMain, TF(S::G_InboxAsk, pkg.originalInf.c_str()).c_str(), FSB_APP_NAME, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
        return;
    std::wstring target;
    if (!PickFolder(g_hMain, target)) return;
    g_lastBackupDir = target;
    auto* job = new BackupJob;
    job->packages.push_back(pkg);
    job->target = target;
    job->si = g_sys;
    StartBackup(job);
}

void DoBackupAll()
{
    if (AnyRunning()) { Msg(g_hMain, T(S::G_Busy)); return; }
    std::wstring target;
    if (!PickFolder(g_hMain, target)) return;
    g_lastBackupDir = target;
    auto* job = new BackupJob;
    job->all = true;
    job->devices = g_devices;
    job->target = target;
    job->si = g_sys;
    StartBackup(job);
}

// ---------------------------------------------------------------------------
// printer migration
// ---------------------------------------------------------------------------
struct PrintJob {
    bool restore = false;
    bool overwrite = false;
    std::wstring folder, exportFile;
    BackupJob* driverJob = nullptr;   // set when the printers are saved together with a driver backup
    PrintMigResult res;
};

DWORD WINAPI PrintThread(LPVOID param)
{
    auto* job = (PrintJob*)param;
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (job->restore) job->res = RestorePrinters(g_hMain, job->exportFile, job->overwrite);
    else job->res = BackupPrinters(g_hMain, job->folder, job->exportFile);
    if (SUCCEEDED(hr)) CoUninitialize();
    if (!PostMessageW(g_hMain, WM_APP_PRINTDONE, 0, (LPARAM)job)) { delete job->driverJob; delete job; }
    return 0;
}

void StartPrintJob(PrintJob* job)
{
    g_pmRunning = true;
    UpdateStatusBar();
    ShowBusy(T(job->restore ? S::BW_PmRestore : S::BW_PmBackup));
    HANDLE t = CreateThread(nullptr, 0, PrintThread, job, 0, nullptr);
    if (t) CloseHandle(t);
    else { g_pmRunning = false; HideBusy(); UpdateStatusBar(); delete job->driverJob; delete job; }
}

std::wstring PrintFailureText(const PrintMigResult& r)
{
    if (r.cancelled) return T(S::G_PmCancelled);
    if (!r.started) return TF(S::G_PmStartFailed, r.startError);
    return TF(S::G_PmFailed, r.exitCode, r.LogTail(12).c_str(), r.logFile.c_str());
}

void DoPrintWizard()
{
    if (!LaunchPrintMigWizard(g_hMain)) Msg(g_hMain, T(S::G_PmUnavailable), MB_ICONWARNING);
}

void DoPrintBackup()
{
    if (AnyRunning()) { Msg(g_hMain, T(S::G_Busy)); return; }
    if (!PrintMigAvailable()) { Msg(g_hMain, T(S::G_PmUnavailable), MB_ICONWARNING); return; }
    std::wstring target;
    if (!PickFolder(g_hMain, target)) return;
    g_lastBackupDir = target;
    std::wstring folder = CreatePrinterBackupFolder(target);
    if (folder.empty()) { Msg(g_hMain, TF(S::E_CopyFailed, GetLastError(), target.c_str()), MB_ICONERROR); return; }
    auto* job = new PrintJob;
    job->folder = folder;
    StartPrintJob(job);
}

void DoPrintRestore()
{
    if (AnyRunning()) { Msg(g_hMain, T(S::G_Busy)); return; }
    if (!PrintMigAvailable()) { Msg(g_hMain, T(S::G_PmUnavailable), MB_ICONWARNING); return; }
    wchar_t file[MAX_PATH * 2] = L"";
    std::wstring filter = util::ReplaceAll(T(S::G_PmFilter), L"|", std::wstring(1, L'\0'));
    filter.push_back(L'\0');
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hMain;
    ofn.lpstrFilter = filter.c_str();
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.lpstrTitle = T(S::G_PmOpenTitle);
    ofn.lpstrInitialDir = g_lastBackupDir.empty() ? nullptr : g_lastBackupDir.c_str();
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER;
    if (!GetOpenFileNameW(&ofn)) return;
    int answer = MessageBoxW(g_hMain, T(S::G_PmOverwrite), FSB_APP_NAME, MB_YESNOCANCEL | MB_ICONQUESTION | MB_DEFBUTTON2);
    if (answer == IDCANCEL) return;
    auto* job = new PrintJob;
    job->restore = true;
    job->overwrite = (answer == IDYES);
    job->exportFile = file;
    StartPrintJob(job);
}

void ShowDriverBackupResult(HWND h, BackupJob& job, const std::wstring& printerLine)
{
    const BackupResult& r = job.result;
    std::wstring text = TF(S::G_BackupDone, r.saved, r.failed, r.folder.c_str());
    if (!printerLine.empty()) text += L"\n\n" + printerLine;
    std::vector<std::wstring> errs = r.errors;
    errs.insert(errs.end(), job.collectErrors.begin(), job.collectErrors.end());
    if (!errs.empty()) {
        text += L"\n\n" + std::wstring(T(S::G_BackupErrors));
        for (size_t i = 0; i < errs.size() && i < 8; ++i) text += L"\n- " + errs[i];
        if (errs.size() > 8) text += L"\n- ...";
    }
    if (MessageBoxW(h, text.c_str(), FSB_APP_NAME, MB_YESNO | (r.failed ? MB_ICONWARNING : MB_ICONINFORMATION)) == IDYES)
        ShellExecuteW(h, L"open", r.folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void AppendPrinterInfo(const std::wstring& folder)
{
    std::wstring t = L"\r\n" + std::wstring(T(S::DI_Printers)) + L"\r\n" + std::wstring(60, L'-') + L"\r\n" +
                     T(S::DI_PrintersHowTo) + L"\r\n";
    util::AppendFileUtf8(folder + L"\\DriverInfo.txt", t);
}

void DoExport()
{
    wchar_t file[MAX_PATH * 2];
    std::wstring def = std::wstring(FSB_APP_NAME) + L"_" + util::ComputerName() + L"_" + util::TodayIso() + L".html";
    wcscpy_s(file, def.c_str());
    std::wstring filter = util::ReplaceAll(T(S::G_ExportFilter), L"|", std::wstring(1, L'\0'));
    filter.push_back(L'\0');
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hMain;
    ofn.lpstrFilter = filter.c_str();
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.lpstrDefExt = L"html";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_EXPLORER;
    if (!GetSaveFileNameW(&ofn)) return;
    std::wstring path = file;
    // make the extension follow the chosen filter if the user did not type one
    static const wchar_t* exts[] = { L".html", L".txt", L".csv" };
    if (ofn.nFilterIndex >= 1 && ofn.nFilterIndex <= 3 && !util::EndsWithI(path, exts[ofn.nFilterIndex - 1]) &&
        !util::EndsWithI(path, L".htm") && !util::EndsWithI(path, L".txt") && !util::EndsWithI(path, L".csv"))
        path += exts[ofn.nFilterIndex - 1];
    if (SaveReport(path, g_devices, g_sys, g_support.vendorDisplay, true))
        Msg(g_hMain, TF(S::G_ExportOk, path.c_str()));
    else
        Msg(g_hMain, TF(S::G_ExportFail, path.c_str()), MB_ICONERROR);
}

// ---------------------------------------------------------------------------
// about dialog (clickable links)
// ---------------------------------------------------------------------------
struct AboutState { HFONT bold = nullptr; HICON icon = nullptr; };

HWND AboutChild(HWND d, const wchar_t* cls, const std::wstring& text, DWORD style, int id,
                int x, int y, int w, int h, HFONT font)
{
    HWND c = CreateWindowExW(0, cls, text.c_str(), WS_CHILD | WS_VISIBLE | style, x, y, w, h, d,
                             (HMENU)(INT_PTR)id, g_hInst, nullptr);
    SendMessageW(c, WM_SETFONT, (WPARAM)(font ? font : g_font), FALSE);
    SetWindowTextW(c, text.c_str());   // lay the text out again with the new font (SysLink)
    return c;
}

INT_PTR CALLBACK AboutProc(HWND d, UINT m, WPARAM w, LPARAM l)
{
    AboutState* st = reinterpret_cast<AboutState*>(GetWindowLongPtrW(d, DWLP_USER));
    switch (m) {
    case WM_INITDIALOG: {
        st = new AboutState;
        SetWindowLongPtrW(d, DWLP_USER, (LONG_PTR)st);
        SetWindowTextW(d, T(S::A_Title));
        st->bold = CreateFontW(-MulDiv(12, (int)g_dpi, 72), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
                               OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                               DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        int icon = GetSystemMetrics(SM_CXICON);
        st->icon = (HICON)LoadImageW(g_hInst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, icon, icon, 0);

        const std::wstring title = std::wstring(L"FixSomeBits UnknownDevicesNG ") + FSB_APP_VERSION;
        const std::wstring copyright = L"Copyright (c) 2026 Markus Debus";
        struct Row { const wchar_t* label; std::wstring url, text; } rows[3] = {
            { T(S::A_Project), FSB_APP_URL, FSB_APP_URL },
            { T(S::A_Website), L"https://www.fixsomebits.net", L"www.fixsomebits.net" },
            { T(S::A_Contact), L"mailto:info@fixsomebits.net", L"info@fixsomebits.net" },
        };
        std::wstring db = std::wstring(T(S::A_Databases)) +
            L"\npci.ids " + g_db.pciInfo.version + L" (" + g_db.pciInfo.source + L")" +
            L"\nusb.ids " + g_db.usbInfo.version + L" (" + g_db.usbInfo.source + L")" +
            L"\n" + TF(S::A_AcpiTable, g_db.acpiInfo.source.c_str());

        int mg = Sc(16), lh = LineHeight(g_font);
        int x0 = mg + icon + Sc(16);
        int labelW = 0, linkW = 0;
        for (const Row& r : rows) {
            labelW = std::max(labelW, TextWidth(g_font, r.label, false));
            linkW = std::max(linkW, TextWidth(g_font, r.text, false));
        }
        int colW = std::max({ Sc(420), TextWidth(st->bold, title, false), labelW + Sc(10) + linkW + Sc(8) });

        AboutChild(d, WC_STATICW, L"", SS_ICON, IDC_AB_ICON, mg, mg, icon, icon, nullptr);
        SendDlgItemMessageW(d, IDC_AB_ICON, STM_SETICON, (WPARAM)st->icon, 0);

        int y = mg;
        int th = LineHeight(st->bold);
        AboutChild(d, WC_STATICW, title, SS_NOPREFIX, -1, x0, y, colW, th, st->bold);
        y += th + Sc(2);
        int dh = TextHeight(g_font, T(S::A_Desc), colW);
        AboutChild(d, WC_STATICW, T(S::A_Desc), SS_NOPREFIX, -1, x0, y, colW, dh, nullptr);
        y += dh + Sc(12);
        AboutChild(d, WC_STATICW, copyright, SS_NOPREFIX, -1, x0, y, colW, lh, nullptr);
        y += lh + Sc(12);
        for (int i = 0; i < 3; ++i) {
            AboutChild(d, WC_STATICW, rows[i].label, SS_NOPREFIX, -1, x0, y, labelW + Sc(4), lh + Sc(2), nullptr);
            AboutChild(d, L"SysLink", L"<a href=\"" + rows[i].url + L"\">" + rows[i].text + L"</a>", WS_TABSTOP,
                       IDC_AB_LINK1 + i, x0 + labelW + Sc(10), y, colW - labelW - Sc(10), lh + Sc(2), nullptr);
            y += lh + Sc(6);
        }
        y += Sc(8);
        int lich = TextHeight(g_font, T(S::A_License), colW);
        AboutChild(d, WC_STATICW, T(S::A_License), SS_NOPREFIX, -1, x0, y, colW, lich, nullptr);
        y += lich + Sc(12);
        int dbh = TextHeight(g_font, db, colW);
        AboutChild(d, WC_STATICW, db, SS_NOPREFIX, -1, x0, y, colW, dbh, nullptr);
        y += dbh + Sc(16);

        int bw = std::max(Sc(88), TextWidth(g_font, L"OK") + Sc(24)), bh = Sc(26);
        int cw = x0 + colW + mg;
        HWND ok = AboutChild(d, WC_BUTTONW, L"OK", WS_TABSTOP | BS_DEFPUSHBUTTON, IDOK, cw - mg - bw, y, bw, bh, nullptr);
        int ch = y + bh + mg - Sc(6);

        RECT r{ 0, 0, cw, ch };
        AdjustWindowRectEx(&r, (DWORD)GetWindowLongW(d, GWL_STYLE), FALSE, (DWORD)GetWindowLongW(d, GWL_EXSTYLE));
        int ww = r.right - r.left, wh = r.bottom - r.top;
        RECT pr;
        GetWindowRect(g_hMain, &pr);
        SetWindowPos(d, nullptr, pr.left + (pr.right - pr.left - ww) / 2, pr.top + (pr.bottom - pr.top - wh) / 3,
                     ww, wh, SWP_NOZORDER);
        SetFocus(ok);
        return FALSE;
    }
    case WM_NOTIFY: {
        const NMHDR* n = reinterpret_cast<const NMHDR*>(l);
        if ((n->code == NM_CLICK || n->code == NM_RETURN) && n->idFrom >= IDC_AB_LINK1 && n->idFrom <= IDC_AB_LINK3) {
            const NMLINK* link = reinterpret_cast<const NMLINK*>(l);
            ShellExecuteW(d, L"open", link->item.szUrl, nullptr, nullptr, SW_SHOWNORMAL);
            return TRUE;
        }
        break;
    }
    case WM_COMMAND:
        if (LOWORD(w) == IDOK || LOWORD(w) == IDCANCEL) { EndDialog(d, LOWORD(w)); return TRUE; }
        break;
    case WM_DESTROY:
        if (st) {
            if (st->bold) DeleteObject(st->bold);
            if (st->icon) DestroyIcon(st->icon);
            delete st;
            SetWindowLongPtrW(d, DWLP_USER, 0);
        }
        break;
    }
    return FALSE;
}

void ShowAbout()
{
    // empty in-memory template; the controls are created and sized in WM_INITDIALOG
    struct alignas(4) {
        DLGTEMPLATE t;
        WORD menu, cls, title;
    } tpl{};
    tpl.t.style = DS_MODALFRAME | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    tpl.t.cx = 200;
    tpl.t.cy = 100;
    DialogBoxIndirectParamW(g_hInst, &tpl.t, g_hMain, AboutProc, 0);
}

void OpenDeviceProperties(const DeviceInfo& d)
{
    std::wstring args = L"devmgr.dll,DeviceProperties_RunDLL /DeviceID \"" + d.instanceId + L"\"";
    ShellExecuteW(g_hMain, L"open", L"rundll32.exe", args.c_str(), nullptr, SW_SHOWNORMAL);
}

// ---------------------------------------------------------------------------
// main window layout / creation
// ---------------------------------------------------------------------------
void SetupColumns(bool create)
{
    const S titles[8] = { S::C_Name, S::C_Status, S::C_Class, S::C_Identified, S::C_HwId, S::C_DrvProvider, S::C_DrvVersion, S::C_DrvDate };
    const int widths[8] = { 270, 230, 110, 290, 340, 150, 110, 90 };
    for (int i = 0; i < 8; ++i) {
        LVCOLUMNW c{};
        c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        c.pszText = const_cast<wchar_t*>(T(titles[i]));
        c.cx = Sc(widths[i]);
        c.iSubItem = i;
        if (create) ListView_InsertColumn(g_hList, i, &c);
        else { c.mask = LVCF_TEXT; ListView_SetColumn(g_hList, i, &c); }
    }
}

void FillFilterCombo()
{
    SendMessageW(g_hFilter, CB_RESETCONTENT, 0, 0);
    SendMessageW(g_hFilter, CB_ADDSTRING, 0, (LPARAM)util::ReplaceAll(T(S::M_FilterAttention), L"&", L"").c_str());
    SendMessageW(g_hFilter, CB_ADDSTRING, 0, (LPARAM)util::ReplaceAll(T(S::M_FilterProblems), L"&", L"").c_str());
    SendMessageW(g_hFilter, CB_ADDSTRING, 0, (LPARAM)util::ReplaceAll(T(S::M_FilterAll), L"&", L"").c_str());
    SendMessageW(g_hFilter, CB_SETCURSEL, (WPARAM)g_filter, 0);
}

void Layout();

void ApplyLanguageMain()
{
    HMENU old = GetMenu(g_hMain);
    SetMenu(g_hMain, BuildMainMenu());
    if (old) DestroyMenu(old);
    SetWindowTextW(g_hSupport, T(S::B_Support));
    SetWindowTextW(g_hRefresh, T(S::B_Refresh));
    SetWindowTextW(g_hLookupBtn, T(S::B_Lookup));
    SetWindowTextW(g_hWuBtn, T(S::B_WuSearch));
    SetWindowTextW(g_hExportBtn, T(S::B_Export));
    FillFilterCombo();
    SetupColumns(false);
    LookupApplyLanguage();
    Layout();                      // button widths follow the texts
    if (g_hLk) LookupLayout();
}

void Layout()
{
    RECT rc;
    GetClientRect(g_hMain, &rc);
    SendMessageW(g_hStatus, WM_SIZE, 0, 0);
    RECT sr;
    GetWindowRect(g_hStatus, &sr);
    int statusH = sr.bottom - sr.top;
    int parts[3] = { Sc(380), Sc(640), -1 };
    SendMessageW(g_hStatus, SB_SETPARTS, 3, (LPARAM)parts);

    int m = Sc(8), btnH = Sc(28), gap = Sc(6), lineH = Sc(20);
    int w = rc.right - 2 * m;
    int y = m;
    int supW = std::max(Sc(200), TextWidth(g_font, T(S::B_Support)) + Sc(48));   // + split-button arrow
    MoveWindow(g_hInfo1, m, y, w - supW - gap, lineH, TRUE);
    MoveWindow(g_hInfo2, m, y + lineH, w - supW - gap, lineH, TRUE);
    MoveWindow(g_hSupport, rc.right - m - supW, y + Sc(4), supW, btnH, TRUE);
    y += 2 * lineH + Sc(8);

    int x = m;
    MoveWindow(g_hFilter, x, y + Sc(2), Sc(340), Sc(300), TRUE);
    x += Sc(340) + gap;
    int bw[4] = { Sc(120), Sc(150), Sc(180), Sc(120) };
    HWND btns[4] = { g_hRefresh, g_hLookupBtn, g_hWuBtn, g_hExportBtn };
    const S btnText[4] = { S::B_Refresh, S::B_Lookup, S::B_WuSearch, S::B_Export };
    for (int i = 0; i < 4; ++i) bw[i] = std::max(bw[i], TextWidth(g_font, T(btnText[i])) + Sc(24));
    for (int i = 0; i < 4; ++i) { MoveWindow(btns[i], x, y, bw[i], btnH, TRUE); x += bw[i] + gap; }
    y += btnH + Sc(8);

    int bottom = rc.bottom - statusH - m;
    int avail = std::max(Sc(120), bottom - y);
    int splitH = Sc(6);
    int listH = std::max(Sc(60), (int)((avail - splitH) * g_split));
    int detH = std::max(Sc(40), avail - splitH - listH);
    MoveWindow(g_hList, m, y, w, listH, TRUE);
    g_splitRect = { m, y + listH, m + w, y + listH + splitH };
    MoveWindow(g_hDetails, m, y + listH + splitH, w, detH, TRUE);
}

void CreateMainControls(HWND h)
{
    g_hInfo1 = CreateWindowExW(0, WC_STATICW, L"", WS_CHILD | WS_VISIBLE | SS_ENDELLIPSIS | SS_NOPREFIX, 0, 0, 10, 10, h, (HMENU)IDC_INFO1, g_hInst, nullptr);
    g_hInfo2 = CreateWindowExW(0, WC_STATICW, L"", WS_CHILD | WS_VISIBLE | SS_ENDELLIPSIS | SS_NOPREFIX, 0, 0, 10, 10, h, (HMENU)IDC_INFO2, g_hInst, nullptr);
    g_hSupport = CreateWindowExW(0, WC_BUTTONW, T(S::B_Support), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_SPLITBUTTON,
                                 0, 0, 10, 10, h, (HMENU)(INT_PTR)IDC_SUPPORT, g_hInst, nullptr);
    g_hFilter = CreateWindowExW(0, WC_COMBOBOXW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                                0, 0, 10, 10, h, (HMENU)IDC_FILTER, g_hInst, nullptr);
    g_hRefresh = MakeButton(h, IDC_REFRESH, T(S::B_Refresh));
    g_hLookupBtn = MakeButton(h, IDC_LOOKUP, T(S::B_Lookup));
    g_hWuBtn = MakeButton(h, IDC_WUSEARCH, T(S::B_WuSearch));
    g_hExportBtn = MakeButton(h, IDC_EXPORT, T(S::B_Export));

    g_hList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL |
                              LVS_SHOWSELALWAYS | LVS_SHAREIMAGELISTS, 0, 0, 10, 10, h, (HMENU)IDC_LIST, g_hInst, nullptr);
    ListView_SetExtendedListViewStyle(g_hList, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_INFOTIP | LVS_EX_HEADERDRAGDROP);
    SetWindowTheme(g_hList, L"Explorer", nullptr);
    g_classImages.cbSize = sizeof(g_classImages);
    if (SetupDiGetClassImageList(&g_classImages)) {
        g_haveClassImages = true;
        ListView_SetImageList(g_hList, g_classImages.ImageList, LVSIL_SMALL);
    }
    SetupColumns(true);

    g_hDetails = CreateWindowExW(WS_EX_CLIENTEDGE, WC_EDITW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE |
                                 ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL, 0, 0, 10, 10, h, (HMENU)IDC_DETAILS, g_hInst, nullptr);
    SendMessageW(g_hDetails, EM_SETLIMITTEXT, 0, 0);
    g_hStatus = CreateWindowExW(0, STATUSCLASSNAMEW, L"", WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP, 0, 0, 0, 0, h,
                                (HMENU)IDC_STATUS, g_hInst, nullptr);
    FillFilterCombo();
    EnumChildWindows(h, SetFontProc, 0);
}

void HandleCommand(HWND h, int id, int code)
{
    DeviceInfo* d = SelectedDevice();
    auto online = [&](Lookup l) {
        if (d && LookupAvailable(d->decoded, l)) util::OpenUrl(LookupUrl(d->decoded, l));
    };
    switch (id) {
    case IDC_FILTER:
        if (code == CBN_SELCHANGE) {
            g_filter = (int)SendMessageW(g_hFilter, CB_GETCURSEL, 0, 0);
            HMENU old = GetMenu(h);
            SetMenu(h, BuildMainMenu());
            if (old) DestroyMenu(old);
            FillList();
        }
        break;
    case IDM_FILTER_ATTENTION: case IDM_FILTER_PROBLEMS: case IDM_FILTER_ALL: {
        g_filter = id - IDM_FILTER_ATTENTION;
        SendMessageW(g_hFilter, CB_SETCURSEL, (WPARAM)g_filter, 0);
        HMENU old = GetMenu(h);
        SetMenu(h, BuildMainMenu());
        if (old) DestroyMenu(old);
        FillList();
        break;
    }
    case IDM_SHOW_HIDDEN: {
        g_showHidden = !g_showHidden;
        HMENU old = GetMenu(h);
        SetMenu(h, BuildMainMenu());
        if (old) DestroyMenu(old);
        RefreshDevices();
        break;
    }
    case IDC_REFRESH: case IDM_REFRESH:
        UpdateSystemInfo();
        RefreshDevices();
        break;
    default:
        if (id == IDM_LANG_AUTO || (id >= IDM_LANG_FIRST && id <= IDM_LANG_LAST)) {
            int langCount = 0;
            const LangInfo* langs = GetLanguages(langCount);
            if (id == IDM_LANG_AUTO) {
                g_langAuto = true;
                SetLanguage(DetectLanguage());
                SaveLanguageSetting(L"auto");
            } else {
                if (id - IDM_LANG_FIRST >= langCount) break;
                g_langAuto = false;
                SetLanguage(langs[id - IDM_LANG_FIRST].id);
                SaveLanguageSetting(langs[id - IDM_LANG_FIRST].code);
            }
            ApplyLanguageMain();
            UpdateSystemInfo();
            RefreshDevices();
            if (g_hLk) LookupDecode();
            if (g_hBusy) { SetWindowTextW(g_hBusy, T(S::BW_Title)); SetWindowTextW(g_hBusyBtn, T(S::BW_Background)); }
        }
        break;
    case IDC_LOOKUP: case IDM_LOOKUP: {
        std::wstring text;
        if (d) {
            for (auto& x : d->hardwareIds) text += x + L"\r\n";
            if (d->hardwareIds.empty()) text = d->PrimaryId();
        }
        OpenLookup(text);
        break;
    }
    case IDC_WUSEARCH: case IDM_WUSEARCH: StartWuSearch(); break;
    case IDM_WUOPEN: util::OpenUrl(L"ms-settings:windowsupdate-optionalupdates"); break;
    case IDM_UPDATEDB: StartDbUpdate(); break;
    case IDM_DEVMGR: ShellExecuteW(h, L"open", L"devmgmt.msc", nullptr, nullptr, SW_SHOWNORMAL); break;
    case IDC_EXPORT: case IDM_EXPORT: DoExport(); break;
    case IDM_BACKUP_SEL: DoBackupSelected(); break;
    case IDM_BACKUP_ALL: DoBackupAll(); break;
    case IDM_PM_WIZARD: DoPrintWizard(); break;
    case IDM_PM_BACKUP: DoPrintBackup(); break;
    case IDM_PM_RESTORE: DoPrintRestore(); break;
    case IDM_EXIT: DestroyWindow(h); break;
    case IDM_WEBSITE: util::OpenUrl(FSB_APP_URL); break;
    case IDM_ABOUT: ShowAbout(); break;
    case IDC_SUPPORT: ShowSupportMenu(); break;
    case IDM_SUP_DIRECT:
        if (g_support.copySerial) {
            util::CopyToClipboard(h, g_sys.Serial());
            util::OpenUrl(g_support.directUrl);
            Msg(h, TF(S::P_SerialCopied, g_sys.Serial().c_str()));
        } else {
            util::OpenUrl(g_support.directUrl);
        }
        break;
    case IDM_SUP_SEARCH: util::OpenUrl(g_support.searchUrl); break;
    case IDM_SUP_BOARD: util::OpenUrl(g_support.boardSearchUrl); break;
    case IDM_SUP_COPYSERIAL:
        if (g_sys.Serial().empty()) Msg(h, T(S::G_NoSerial));
        else util::CopyToClipboard(h, g_sys.Serial());
        break;
    case IDM_SUP_COPYINFO: util::CopyToClipboard(h, g_sys.ToText()); break;
    case IDM_ON_CATALOG_FULL: online(Lookup::CatalogFull); break;
    case IDM_ON_CATALOG_SHORT: online(Lookup::CatalogShort); break;
    case IDM_ON_DEVICEHUNT: online(Lookup::DeviceHunt); break;
    case IDM_ON_REPO: online(Lookup::IdRepository); break;
    case IDM_ON_LINUXHW: online(Lookup::LinuxHardware); break;
    case IDM_ON_WEB: online(Lookup::WebSearch); break;
    case IDM_ON_ACPIREG: online(Lookup::AcpiRegistry); break;
    case IDM_TO_LOOKUP:
        if (d) {
            std::wstring text;
            for (auto& x : d->hardwareIds) text += x + L"\r\n";
            for (auto& x : d->compatibleIds) text += x + L"\r\n";
            if (text.empty()) text = d->instanceId;
            OpenLookup(text);
        }
        break;
    case IDM_COPY_HWID: if (d) util::CopyToClipboard(h, d->PrimaryId()); break;
    case IDM_COPY_DETAILS: if (d) util::CopyToClipboard(h, DeviceDetails(*d, g_support.vendorDisplay)); break;
    case IDM_PROPERTIES: if (d) OpenDeviceProperties(*d); break;
    }
}

LRESULT HandleListNotify(NMHDR* nm)
{
    switch (nm->code) {
    case LVN_ITEMCHANGED: {
        auto* lv = (NMLISTVIEW*)nm;
        if ((lv->uChanged & LVIF_STATE) && (lv->uNewState & LVIS_SELECTED)) ShowDetails();
        break;
    }
    case NM_DBLCLK:
        if (DeviceInfo* d = SelectedDevice()) if (d->present) OpenDeviceProperties(*d);
        break;
    case LVN_COLUMNCLICK: {
        auto* lv = (NMLISTVIEW*)nm;
        if (g_sortCol == lv->iSubItem) g_sortAsc = !g_sortAsc;
        else { g_sortCol = lv->iSubItem; g_sortAsc = true; }
        FillList();
        break;
    }
    case LVN_KEYDOWN: {
        auto* kd = (NMLVKEYDOWN*)nm;
        if (kd->wVKey == 'C' && (GetKeyState(VK_CONTROL) & 0x8000))
            if (DeviceInfo* d = SelectedDevice()) util::CopyToClipboard(g_hMain, d->PrimaryId());
        break;
    }
    case NM_CUSTOMDRAW: {
        auto* cd = (NMLVCUSTOMDRAW*)nm;
        if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
        if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
            int idx = (int)cd->nmcd.lItemlParam;
            if (idx >= 0 && idx < (int)g_devices.size()) {
                const DeviceInfo& d = g_devices[(size_t)idx];
                switch (d.state) {
                case DevState::Problem: cd->clrTextBk = RGB(253, 222, 222); break;
                case DevState::Generic: cd->clrTextBk = RGB(255, 241, 196); break;
                case DevState::Disabled:
                case DevState::NotPresent: cd->clrText = RGB(120, 126, 140); break;
                default:
                    if (!d.wuOffers.empty()) cd->clrTextBk = RGB(222, 236, 252);
                    break;
                }
            }
            return CDRF_NEWFONT;
        }
        break;
    }
    }
    return 0;
}

LRESULT CALLBACK MainProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE:
        g_hMain = h;
        g_dpi = WindowDpi(h);
        CreateFonts();
        CreateMainControls(h);
        SetMenu(h, BuildMainMenu());
        UpdateSystemInfo();
        PostMessageW(h, WM_APP_REFRESH, 0, 0);
        return 0;
    case WM_APP_REFRESH:
        RefreshDevices();
        if (g_startLookupWanted) { g_startLookupWanted = false; OpenLookup(g_startLookup); }
        return 0;
    case WM_SIZE:
        Layout();
        return 0;
    case WM_GETMINMAXINFO: {
        auto* mm = (MINMAXINFO*)lp;
        mm->ptMinTrackSize.x = Sc(960);
        mm->ptMinTrackSize.y = Sc(520);
        return 0;
    }
    case WM_DPICHANGED: {
        UINT oldDpi = g_dpi;
        g_dpi = HIWORD(wp);
        CreateFonts();
        EnumChildWindows(h, SetFontProc, 0);
        for (int i = 0; i < 8; ++i) {
            int cw = ListView_GetColumnWidth(g_hList, i);
            ListView_SetColumnWidth(g_hList, i, MulDiv(cw, (int)g_dpi, (int)oldDpi));
        }
        RECT* r = (RECT*)lp;
        SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        Layout();
        if (g_hLk) EnumChildWindows(g_hLk, SetFontProc, 0);
        return 0;
    }
    case WM_CTLCOLORSTATIC:
        if ((HWND)lp == g_hDetails) {
            SetBkColor((HDC)wp, GetSysColor(COLOR_WINDOW));
            return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
        }
        break;
    case WM_SETCURSOR:
        if ((HWND)wp == h && LOWORD(lp) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(h, &pt);
            if (PtInRect(&g_splitRect, pt)) { SetCursor(LoadCursor(nullptr, IDC_SIZENS)); return TRUE; }
        }
        break;
    case WM_LBUTTONDOWN: {
        POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        if (PtInRect(&g_splitRect, pt)) { g_dragSplit = true; SetCapture(h); }
        return 0;
    }
    case WM_MOUSEMOVE:
        if (g_dragSplit) {
            RECT lr, dr;
            GetWindowRect(g_hList, &lr);
            GetWindowRect(g_hDetails, &dr);
            POINT top{ 0, lr.top }, bottom{ 0, dr.bottom };
            ScreenToClient(h, &top);
            ScreenToClient(h, &bottom);
            int y = GET_Y_LPARAM(lp);
            float f = (float)(y - top.y) / (float)std::max(1L, bottom.y - top.y);
            g_split = std::min(0.9f, std::max(0.15f, f));
            Layout();
        }
        return 0;
    case WM_LBUTTONUP:
        if (g_dragSplit) { g_dragSplit = false; ReleaseCapture(); }
        return 0;
    case WM_COMMAND:
        HandleCommand(h, LOWORD(wp), HIWORD(wp));
        return 0;
    case WM_NOTIFY: {
        auto* nm = (NMHDR*)lp;
        if (nm->hwndFrom == g_hList) return HandleListNotify(nm);
        if (nm->hwndFrom == g_hSupport && nm->code == BCN_DROPDOWN) { ShowSupportMenu(); return 0; }
        break;
    }
    case WM_CONTEXTMENU:
        if ((HWND)wp == g_hList) { ShowListContextMenu(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); return 0; }
        break;
    case WM_APP_WUDONE: {
        std::unique_ptr<WuJob> job((WuJob*)lp);
        g_wuRunning = false;
        HideBusy();
        EnableWindow(g_hWuBtn, TRUE);
        if (FAILED(job->hr)) {
            UpdateStatusBar();
            Msg(h, TF(S::G_WuFail, (unsigned)job->hr), MB_ICONWARNING);
            return 0;
        }
        g_wu = job->drivers;
        g_wuDone = true;
        int matched = ApplyWuMatches();
        FillList();
        if (g_wu.empty()) Msg(h, T(S::G_WuNone));
        else Msg(h, TF(S::G_WuResult, (int)g_wu.size(), matched));
        return 0;
    }
    case WM_APP_DBDONE: {
        std::unique_ptr<DbJob> job((DbJob*)lp);
        g_dbRunning = false;
        HideBusy();
        g_db.Load();
        RefreshDevices();
        if (g_hLk) LookupDecode();
        Msg(h, TF(S::G_DbResult, job->pci.c_str(), job->usb.c_str()));
        return 0;
    }
    case WM_APP_BACKUPPROGRESS: {
        std::unique_ptr<BackupProgressMsg> m((BackupProgressMsg*)lp);
        int shown = std::min(m->done + 1, m->total);
        g_backupStatus = TF(S::SB_Backup, shown, m->total);
        UpdateBusyProgress(TF(S::BW_Backup, shown, m->total, m->name.c_str()), m->done, m->total);
        UpdateStatusBar();
        return 0;
    }
    case WM_APP_BACKUPDONE: {
        std::unique_ptr<BackupJob> job((BackupJob*)lp);
        g_backupRunning = false;
        HideBusy();
        UpdateStatusBar();
        if (job->packages.empty()) { Msg(h, T(S::G_BackupNone)); return 0; }
        const BackupResult& r = job->result;
        if (r.folder.empty()) {
            Msg(h, TF(S::G_BackupFailed, r.errors.empty() ? L"" : r.errors[0].c_str()), MB_ICONERROR);
            return 0;
        }
        // optionally save the printers themselves into the same folder
        if (job->all && r.saved > 0 && PrintMigAvailable() &&
            MessageBoxW(h, T(S::G_PmAskWithDrivers), FSB_APP_NAME, MB_YESNO | MB_ICONQUESTION) == IDYES) {
            auto* pj = new PrintJob;
            pj->folder = r.folder;
            pj->driverJob = job.release();
            StartPrintJob(pj);
            return 0;
        }
        ShowDriverBackupResult(h, *job, L"");
        return 0;
    }
    case WM_APP_PRINTDONE: {
        std::unique_ptr<PrintJob> job((PrintJob*)lp);
        std::unique_ptr<BackupJob> driverJob(job->driverJob);
        g_pmRunning = false;
        HideBusy();
        UpdateStatusBar();
        const PrintMigResult& r = job->res;
        if (driverJob) {
            std::wstring line;
            if (r.Ok()) { AppendPrinterInfo(job->folder); line = T(S::G_PmLineOk); }
            else line = r.cancelled ? T(S::G_PmLineCancel) : T(S::G_PmLineFail);
            ShowDriverBackupResult(h, *driverJob, line);
            return 0;
        }
        if (!r.Ok()) { Msg(h, PrintFailureText(r), r.cancelled ? MB_ICONINFORMATION : MB_ICONWARNING); return 0; }
        if (job->restore) { Msg(h, TF(S::G_PmRestoreOk, job->exportFile.c_str())); return 0; }
        if (MessageBoxW(h, TF(S::G_PmBackupOk, job->exportFile.c_str()).c_str(), FSB_APP_NAME, MB_YESNO | MB_ICONINFORMATION) == IDYES)
            ShellExecuteW(h, L"open", job->folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        return 0;
    }
    case WM_DESTROY:
        if (g_haveClassImages) SetupDiDestroyClassImageList(&g_classImages);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

// ---------------------------------------------------------------------------
// command line
// ---------------------------------------------------------------------------
void ConsoleOut(const std::wstring& text)
{
    static bool attached = false;
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    if ((out == nullptr || out == INVALID_HANDLE_VALUE || GetFileType(out) == FILE_TYPE_UNKNOWN) && !attached) {
        attached = AttachConsole(ATTACH_PARENT_PROCESS) != FALSE;
        out = GetStdHandle(STD_OUTPUT_HANDLE);
        if (attached && (out == nullptr || out == INVALID_HANDLE_VALUE))
            out = CreateFileW(L"CONOUT$", GENERIC_WRITE, FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    }
    if (out == nullptr || out == INVALID_HANDLE_VALUE) return;
    DWORD mode, written;
    if (GetConsoleMode(out, &mode)) {
        WriteConsoleW(out, text.c_str(), (DWORD)text.size(), &written, nullptr);
    } else {
        std::string u = util::WideToUtf8(util::ReplaceAll(util::ReplaceAll(text, L"\r\n", L"\n"), L"\n", L"\r\n"));
        WriteFile(out, u.data(), (DWORD)u.size(), &written, nullptr);
    }
}

int RunCommandLine(const std::vector<std::wstring>& args, bool& handled)
{
    handled = false;
    bool all = false;
    std::wstring reportPath, backupPath, printersPath;
    bool withPrinters = false;
    std::vector<std::wstring> decode;
    bool help = false, wantDecode = false;
    for (size_t i = 0; i < args.size(); ++i) {
        std::wstring a = util::Lower(args[i]);
        if (a == L"/?" || a == L"-?" || a == L"/help" || a == L"-h" || a == L"--help") help = true;
        else if (a == L"/all" || a == L"-all") { all = true; g_filter = 2; }
        else if (a == L"/lookup" || a == L"-lookup") {
            g_startLookupWanted = true;
            for (++i; i < args.size(); ++i) g_startLookup += args[i] + L"\r\n";
        }
        else if (a == L"/hidden" || a == L"-hidden") g_showHidden = true;
        else if ((a == L"/report" || a == L"-report") && i + 1 < args.size()) reportPath = args[++i];
        else if ((a == L"/backupdrivers" || a == L"-backupdrivers") && i + 1 < args.size()) backupPath = args[++i];
        else if ((a == L"/backupprinters" || a == L"-backupprinters") && i + 1 < args.size()) printersPath = args[++i];
        else if (a == L"/printers" || a == L"-printers") withPrinters = true;
        else if (a == L"/decode" || a == L"-decode") {
            wantDecode = true;
            for (++i; i < args.size(); ++i) decode.push_back(args[i]);
        }
        else if (a.rfind(L"/lang:", 0) == 0 || a.rfind(L"-lang:", 0) == 0) { /* handled earlier */ }
    }
    if (help) {
        handled = true;
        ConsoleOut(TF(S::CL_Help, FSB_APP_VERSION));
        return 0;
    }
    if (wantDecode) {
        handled = true;
        std::wstring text;
        for (auto& d : decode) text += d + L"\n";
        ConsoleOut(DecodeText(text) + L"\r\n");
        return 0;
    }
    if (!backupPath.empty()) {
        handled = true;
        SystemInfo si = ReadSystemInfo();
        auto devs = EnumerateDevices(false);
        std::vector<std::wstring> errors;
        auto pkgs = CollectThirdPartyPackages(devs, errors);
        if (pkgs.empty()) { ConsoleOut(std::wstring(T(S::G_BackupNone)) + L"\n"); return 2; }
        CreateDirectoryW(backupPath.c_str(), nullptr);
        BackupResult r = BackupPackages(pkgs, backupPath, si, nullptr);
        for (auto& e : errors) ConsoleOut(e + L"\n");
        for (auto& e : r.errors) ConsoleOut(e + L"\n");
        if (r.folder.empty()) return 2;
        ConsoleOut(TF(S::CL_BackupResult, r.saved, r.folder.c_str(), r.failed));
        int rc = r.failed ? 1 : 0;
        if (withPrinters) {
            if (!PrintMigAvailable()) { ConsoleOut(std::wstring(T(S::G_PmUnavailable)) + L"\n"); return 1; }
            std::wstring exportFile;
            PrintMigResult pr = BackupPrinters(nullptr, r.folder, exportFile);
            if (pr.Ok()) { AppendPrinterInfo(r.folder); ConsoleOut(TF(S::CL_PrintersOk, exportFile.c_str())); }
            else { ConsoleOut(TF(S::CL_PrintersFail, pr.exitCode, pr.logFile.c_str())); rc = 1; }
        }
        return rc;
    }
    if (!printersPath.empty()) {
        handled = true;
        if (!PrintMigAvailable()) { ConsoleOut(std::wstring(T(S::G_PmUnavailable)) + L"\n"); return 2; }
        CreateDirectoryW(printersPath.c_str(), nullptr);
        std::wstring folder = CreatePrinterBackupFolder(printersPath);
        if (folder.empty()) return 2;
        std::wstring exportFile;
        PrintMigResult pr = BackupPrinters(nullptr, folder, exportFile);
        if (!pr.Ok()) {
            ConsoleOut(pr.started ? TF(S::CL_PrintersFail, pr.exitCode, pr.logFile.c_str()) : PrintFailureText(pr) + L"\n");
            return 2;
        }
        ConsoleOut(TF(S::CL_PrintersOk, exportFile.c_str()));
        return 0;
    }
    if (!reportPath.empty()) {
        handled = true;
        SystemInfo si = ReadSystemInfo();
        SupportTarget st = GetSupportTarget(si);
        auto devs = EnumerateDevices(g_showHidden);
        int problems = 0, generic = 0;
        for (auto& d : devs) {
            if (d.state == DevState::Problem) ++problems;
            else if (d.state == DevState::Generic) ++generic;
        }
        if (!SaveReport(reportPath, devs, si, st.vendorDisplay, all)) {
            ConsoleOut(TF(S::CL_ReportFail, reportPath.c_str()));
            return 2;
        }
        ConsoleOut(TF(S::CL_ReportOk, reportPath.c_str(), problems, generic));
        return (problems + generic) > 0 ? 1 : 0;
    }
    return 0;
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nShow)
{
    g_hInst = hInst;

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<std::wstring> args;
    for (int i = 1; i < argc; ++i) args.push_back(argv[i]);
    if (argv) LocalFree(argv);

    LoadSettings();
    Lang lang = DetectLanguage();
    if (LangFromCode(g_settings.language, lang)) g_langAuto = false;   // "auto" or empty keeps the detected language
    for (auto& a : args) {
        std::wstring l = util::Lower(a);
        if ((l.rfind(L"/lang:", 0) == 0 || l.rfind(L"-lang:", 0) == 0) && LangFromCode(l.substr(6), lang)) g_langAuto = false;
    }
    SetLanguage(lang);
    g_db.Load();

    bool handled = false;
    int rc = RunCommandLine(args, handled);
    if (handled) return rc;

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);   // folder picker
    INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES | ICC_STANDARD_CLASSES | ICC_PROGRESS_CLASS |
                                                ICC_LINK_CLASS };
    InitCommonControlsEx(&icc);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = MainProc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_APP));
    wc.hIconSm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                                   GetSystemMetrics(SM_CYSMICON), 0);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = kMainClass;
    RegisterClassExW(&wc);
    wc.lpfnWndProc = LookupProc;
    wc.lpszClassName = kLookupClass;
    RegisterClassExW(&wc);
    wc.lpfnWndProc = BusyProc;
    wc.lpszClassName = kBusyClass;
    RegisterClassExW(&wc);

    // initial size: 1180 x 780 at the DPI of the primary monitor, centred
    HDC dc = GetDC(nullptr);
    g_dpi = (UINT)GetDeviceCaps(dc, LOGPIXELSX);
    ReleaseDC(nullptr, dc);
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int w = std::min(Sc(1180), (int)(work.right - work.left));
    int h = std::min(Sc(780), (int)(work.bottom - work.top));
    int x = work.left + ((work.right - work.left) - w) / 2;
    int y = work.top + ((work.bottom - work.top) - h) / 2;

    std::wstring title = std::wstring(FSB_APP_NAME) + L" " + FSB_APP_VERSION + L" - " + util::ComputerName();
    HWND hwnd = CreateWindowExW(0, kMainClass, title.c_str(), WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, x, y, w, h,
                                nullptr, nullptr, hInst, nullptr);
    if (!hwnd) return 1;
    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    ACCEL acc[] = {
        { FVIRTKEY, VK_F5, IDM_REFRESH },
        { FVIRTKEY | FCONTROL, 'L', IDM_LOOKUP },
        { FVIRTKEY | FCONTROL, 'S', IDM_EXPORT },
        { FVIRTKEY | FCONTROL, 'B', IDM_BACKUP_SEL },
    };
    g_accel = CreateAcceleratorTableW(acc, 4);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (g_hLk && (msg.hwnd == g_hLk || IsChild(g_hLk, msg.hwnd))) {
            if (IsDialogMessageW(g_hLk, &msg)) continue;
        } else {
            if (TranslateAcceleratorW(hwnd, g_accel, &msg)) continue;
            if (IsDialogMessageW(hwnd, &msg)) continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    DestroyAcceleratorTable(g_accel);
    return 0;
}
