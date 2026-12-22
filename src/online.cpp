// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - online services, support links, settings, Windows Update
// Copyright (c) 2026 Markus Debus
#include "online.h"
#include "iddb.h"
#include "lang.h"
#include <urlmon.h>
#include <oleauto.h>
#include <cwctype>

Settings g_settings;

namespace {

const wchar_t* kDefaultSearch = L"https://www.google.com/search?q={Q}";

struct VendorDef {
    const wchar_t* key;        // lower case, matched against the manufacturer string
    const wchar_t* display;
    const wchar_t* url;        // direct support URL template (may be empty)
    bool copySerial;
    const wchar_t* domain;     // used for a site-restricted web search
    const wchar_t* boardUrl;   // template used when the target is a mainboard (may be empty -> url)
};

// Placeholders: {SERIAL} {MODEL} {SLUG} {VENDOR} {LOCALE} (e.g. de-de) {LANG} (e.g. de)
// {MODEL} is the model without a trailing "(...)" part, {SLUG} the same with "-" instead of spaces.
const VendorDef kVendors[] = {
    { L"dell",       L"Dell",      L"https://www.dell.com/support/home/{LOCALE}/product-support/servicetag/{SERIAL}/drivers", false, L"dell.com", nullptr },
    { L"lenovo",     L"Lenovo",    L"https://pcsupport.lenovo.com/",                       true,  L"lenovo.com", nullptr },
    { L"hewlett",    L"HP",        L"https://support.hp.com/{LOCALE}/drivers",             true,  L"hp.com", nullptr },
    { L"hp",         L"HP",        L"https://support.hp.com/{LOCALE}/drivers",             true,  L"hp.com", nullptr },
    { L"acer",       L"Acer",      L"https://www.acer.com/{LOCALE}/support",               true,  L"acer.com", nullptr },
    { L"micro-star", L"MSI",       L"https://www.msi.com/search/{SLUG}",                   false, L"msi.com",
      L"https://www.msi.com/Motherboard/{SLUG}/support" },
    { L"msi",        L"MSI",       L"https://www.msi.com/search/{SLUG}",                   false, L"msi.com",
      L"https://www.msi.com/Motherboard/{SLUG}/support" },
    { L"gigabyte",   L"Gigabyte",  L"https://www.gigabyte.com/Search?kw={MODEL}",          false, L"gigabyte.com", nullptr },
    { L"asustek",    L"ASUS",      L"",                                                    false, L"asus.com", nullptr },
    { L"asus",       L"ASUS",      L"",                                                    false, L"asus.com", nullptr },
    { L"asrock",     L"ASRock",    L"",                                                    false, L"asrock.com", nullptr },
    { L"fujitsu",    L"Fujitsu",   L"",                                                    false, L"fujitsu.com", nullptr },
    { L"medion",     L"Medion",    L"",                                                    false, L"medion.com", nullptr },
    { L"microsoft",  L"Microsoft", L"",                                                    false, L"microsoft.com", nullptr },
    { L"toshiba",    L"Toshiba / Dynabook", L"",                                           false, L"dynabook.com", nullptr },
    { L"dynabook",   L"Dynabook",  L"",                                                    false, L"dynabook.com", nullptr },
    { L"samsung",    L"Samsung",   L"",                                                    false, L"samsung.com", nullptr },
    { L"wortmann",   L"TERRA (Wortmann)", L"",                                             false, L"wortmann.de", nullptr },
    { L"terra",      L"TERRA (Wortmann)", L"",                                             false, L"wortmann.de", nullptr },
    { L"supermicro", L"Supermicro", L"",                                                   false, L"supermicro.com", nullptr },
    { L"intel",      L"Intel",     L"",                                                    false, L"intel.com", nullptr },
    { L"panasonic",  L"Panasonic", L"",                                                    false, L"panasonic.com", nullptr },
    { L"getac",      L"Getac",     L"",                                                    false, L"getac.com", nullptr },
    { L"huawei",     L"Huawei",    L"",                                                    false, L"huawei.com", nullptr },
    { L"razer",      L"Razer",     L"",                                                    false, L"razer.com", nullptr },
    { L"framework",  L"Framework", L"",                                                    false, L"frame.work", nullptr },
    { L"biostar",    L"Biostar",   L"",                                                    false, L"biostar.com.tw", nullptr },
};

bool VendorMatches(const std::wstring& vendorLower, const std::wstring& key)
{
    if (key.size() >= 4) return vendorLower.find(key) != std::wstring::npos;
    // short keys (hp, msi) must be a whole word
    size_t p = 0;
    while ((p = vendorLower.find(key, p)) != std::wstring::npos) {
        bool startOk = p == 0 || !std::iswalnum(vendorLower[p - 1]);
        bool endOk = p + key.size() >= vendorLower.size() || !std::iswalnum(vendorLower[p + key.size()]);
        if (startOk && endOk) return true;
        ++p;
    }
    return false;
}

std::wstring Locale()
{
    wchar_t buf[LOCALE_NAME_MAX_LENGTH] = L"";
    // the user's regional settings decide the site locale; German UI on a non-German locale -> de-de
    if (GetLanguage() == Lang::German && GetUserDefaultLocaleName(buf, LOCALE_NAME_MAX_LENGTH) > 0 &&
        !util::StartsWithI(buf, L"de-")) return L"de-de";
    if (GetUserDefaultLocaleName(buf, LOCALE_NAME_MAX_LENGTH) > 0) {
        std::wstring l = util::Lower(buf);
        if (l.size() == 5 && l[2] == L'-') return l;
    }
    return L"en-us";
}

// "PRO B660M-A DDR4 (MS-7D43)" -> "PRO B660M-A DDR4": the board code in brackets only disturbs searches
std::wstring CleanModel(const std::wstring& m)
{
    std::wstring r;
    int depth = 0;
    for (wchar_t c : m) {
        if (c == L'(' || c == L'[') { ++depth; continue; }
        if ((c == L')' || c == L']') && depth > 0) { --depth; continue; }
        if (depth == 0) r += c;
    }
    r = util::Trim(r);
    if (r.empty()) r = util::Trim(m);   // the whole name was in brackets
    // collapse double spaces
    std::wstring out;
    for (wchar_t c : r) if (!(c == L' ' && !out.empty() && out.back() == L' ')) out += c;
    return out;
}

// "PRO B660M-A DDR4" -> "PRO-B660M-A-DDR4" (URL path of manufacturer product pages)
std::wstring Slug(const std::wstring& m)
{
    std::wstring r;
    for (wchar_t c : CleanModel(m)) {
        if (std::iswalnum(c) || c == L'-' || c == L'_' || c == L'.') r += c;
        else if (!r.empty() && r.back() != L'-') r += L'-';
    }
    while (!r.empty() && r.back() == L'-') r.pop_back();
    return r;
}

std::wstring Fill(std::wstring tpl, const std::wstring& vendor, const std::wstring& model, const std::wstring& serial)
{
    std::wstring loc = Locale();
    tpl = util::ReplaceAll(tpl, L"{SERIAL}", util::UrlEncode(serial));
    tpl = util::ReplaceAll(tpl, L"{SLUG}", util::UrlEncode(Slug(model)));
    tpl = util::ReplaceAll(tpl, L"{MODEL}", util::UrlEncode(CleanModel(model)));
    tpl = util::ReplaceAll(tpl, L"{VENDOR}", util::UrlEncode(vendor));
    tpl = util::ReplaceAll(tpl, L"{LOCALE}", loc);
    tpl = util::ReplaceAll(tpl, L"{LANG}", loc.substr(0, 2));
    return tpl;
}

std::wstring WebSearch(const std::wstring& query)
{
    std::wstring tpl = g_settings.searchUrl.empty() ? kDefaultSearch : g_settings.searchUrl;
    return util::ReplaceAll(tpl, L"{Q}", util::UrlEncode(query));
}

// ---- late-bound COM helper (Windows Update Agent API) --------------------------
HRESULT Invoke(IDispatch* obj, const wchar_t* name, WORD flags, VARIANT* result, VARIANT* args = nullptr, UINT argc = 0)
{
    if (!obj) return E_POINTER;
    DISPID id;
    LPOLESTR n = const_cast<LPOLESTR>(name);
    HRESULT hr = obj->GetIDsOfNames(IID_NULL, &n, 1, LOCALE_USER_DEFAULT, &id);
    if (FAILED(hr)) return hr;
    DISPPARAMS dp{ args, nullptr, argc, 0 };
    if (result) VariantInit(result);
    return obj->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT, flags, &dp, result, nullptr, nullptr);
}

IDispatch* GetObj(IDispatch* obj, const wchar_t* name, HRESULT& hr, VARIANT* args = nullptr, UINT argc = 0, WORD flags = DISPATCH_PROPERTYGET | DISPATCH_METHOD)
{
    VARIANT v;
    hr = Invoke(obj, name, flags, &v, args, argc);
    if (FAILED(hr)) return nullptr;
    if (v.vt != VT_DISPATCH || !v.pdispVal) { VariantClear(&v); hr = E_UNEXPECTED; return nullptr; }
    return v.pdispVal;   // ownership passes to the caller
}

std::wstring GetStr(IDispatch* obj, const wchar_t* name)
{
    VARIANT v;
    if (FAILED(Invoke(obj, name, DISPATCH_PROPERTYGET, &v))) return L"";
    std::wstring r;
    if (v.vt == VT_BSTR && v.bstrVal) r = v.bstrVal;
    else if (v.vt == VT_DATE) {
        SYSTEMTIME st;
        if (VariantTimeToSystemTime(v.date, &st)) r = util::Format(L"%04u-%02u-%02u", st.wYear, st.wMonth, st.wDay);
    }
    VariantClear(&v);
    return r;
}

long GetLong(IDispatch* obj, const wchar_t* name)
{
    VARIANT v;
    if (FAILED(Invoke(obj, name, DISPATCH_PROPERTYGET, &v))) return 0;
    VARIANT x;
    VariantInit(&x);
    long r = 0;
    if (SUCCEEDED(VariantChangeType(&x, &v, 0, VT_I4))) r = x.lVal;
    VariantClear(&v);
    VariantClear(&x);
    return r;
}

// IWindowsDriverUpdate {B383CD1A-5CE9-4504-9F63-764B1236F191}
const IID kIID_IWindowsDriverUpdate = { 0xb383cd1a, 0x5ce9, 0x4504, { 0x9f, 0x63, 0x76, 0x4b, 0x12, 0x36, 0xf1, 0x91 } };
// UpdateSession class {4CB43D7F-7EEE-4906-8698-60DA1C38F2FE}
const CLSID kCLSID_UpdateSession = { 0x4cb43d7f, 0x7eee, 0x4906, { 0x86, 0x98, 0x60, 0xda, 0x1c, 0x38, 0xf2, 0xfe } };

bool DownloadOne(const wchar_t* url, const wchar_t* fileName, const char* marker, std::wstring& result)
{
    std::wstring tmpDir = util::LocalDataDir();
    std::wstring tmp = tmpDir + L"\\" + fileName + L".download";
    // cache buster: URLDownloadToFile may otherwise return an older copy from the IE cache
    std::wstring fullUrl = std::wstring(url) + util::Format(L"?t=%llu", (unsigned long long)GetTickCount64());
    HRESULT hr = URLDownloadToFileW(nullptr, fullUrl.c_str(), tmp.c_str(), 0, nullptr);
    if (FAILED(hr)) { result = TF(S::G_DbFail, util::Format(L"0x%08X", (unsigned)hr).c_str()); return false; }
    std::string data;
    if (!util::ReadFileBytes(tmp, data) || data.size() < 100000 || data.find(marker) == std::string::npos) {
        DeleteFileW(tmp.c_str());
        result = TF(S::G_DbFail, T(S::G_DbInvalid));
        return false;
    }
    std::wstring ver = IdDatabase::PeekVersion(data);
    std::wstring dest = IdDatabase::PreferredSaveDir() + L"\\" + fileName;
    if (!MoveFileExW(tmp.c_str(), dest.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)) {
        DeleteFileW(tmp.c_str());
        result = TF(S::G_DbFail, util::Format(L"%lu", GetLastError()).c_str());
        return false;
    }
    result = TF(S::G_DbOk, ver.c_str());
    return true;
}

} // namespace

// The settings are read from UnknownDevicesNG.ini next to the program. The language chosen in
// the menu is saved there too; if that folder is not writable (e.g. Program Files), it is saved
// in %LOCALAPPDATA%\UnknownDevicesNG\UnknownDevicesNG.ini instead.
static std::wstring ExeIni() { return util::ExeDir() + L"\\UnknownDevicesNG.ini"; }
static std::wstring LocalIni() { return util::LocalDataDir() + L"\\UnknownDevicesNG.ini"; }

void LoadSettings()
{
    std::wstring ini = ExeIni();
    wchar_t buf[2048];
    GetPrivateProfileStringW(L"Settings", L"Language", L"", buf, 2048, ini.c_str());
    g_settings.language = util::Lower(util::Trim(buf));
    if (g_settings.language.empty() && util::FileExists(LocalIni())) {
        GetPrivateProfileStringW(L"Settings", L"Language", L"", buf, 2048, LocalIni().c_str());
        g_settings.language = util::Lower(util::Trim(buf));
    }
    GetPrivateProfileStringW(L"Settings", L"SearchUrl", L"", buf, 2048, ini.c_str());
    g_settings.searchUrl = util::Trim(buf);
    g_settings.supportUrls.clear();
    std::vector<wchar_t> sec(32768, 0);
    DWORD n = GetPrivateProfileSectionW(L"SupportUrls", sec.data(), (DWORD)sec.size(), ini.c_str());
    for (const wchar_t* p = sec.data(); p < sec.data() + n && *p; p += wcslen(p) + 1) {
        std::wstring line = p;
        size_t eq = line.find(L'=');
        if (eq == std::wstring::npos || line[0] == L';' || line[0] == L'#') continue;
        g_settings.supportUrls.emplace_back(util::Lower(util::Trim(line.substr(0, eq))), util::Trim(line.substr(eq + 1)));
    }
}

void SaveLanguageSetting(const std::wstring& code)
{
    g_settings.language = code;
    std::wstring ini = (util::FileExists(ExeIni()) || util::IsDirWritable(util::ExeDir())) ? ExeIni() : LocalIni();
    if (!WritePrivateProfileStringW(L"Settings", L"Language", code.c_str(), ini.c_str()) && ini == ExeIni())
        WritePrivateProfileStringW(L"Settings", L"Language", code.c_str(), LocalIni().c_str());
}

bool LookupAvailable(const DecodedId& d, Lookup what)
{
    switch (what) {
    case Lookup::CatalogFull:
    case Lookup::CatalogShort:
    case Lookup::WebSearch:
        return !d.normalized.empty();
    case Lookup::DeviceHunt:
    case Lookup::IdRepository:
    case Lookup::LinuxHardware:
        return d.hasVen && d.hasDev && (d.usbNamespace || d.kind == IdKind::Pci);
    case Lookup::AcpiRegistry:
        return d.kind == IdKind::Acpi || d.kind == IdKind::Monitor;
    }
    return false;
}

std::wstring LookupUrl(const DecodedId& d, Lookup what)
{
    std::wstring v = util::Lower(util::Hex(d.ven, 4)), p = util::Lower(util::Hex(d.dev, 4));
    switch (what) {
    case Lookup::CatalogFull:
        return L"https://www.catalog.update.microsoft.com/Search.aspx?q=" + util::UrlEncode(d.FullQuery());
    case Lookup::CatalogShort:
        return L"https://www.catalog.update.microsoft.com/Search.aspx?q=" + util::UrlEncode(d.ShortQuery());
    case Lookup::DeviceHunt:
        return util::Format(L"https://devicehunt.com/search/type/%ls/vendor/%ls/device/%ls",
                            d.usbNamespace ? L"usb" : L"pci", util::Hex(d.ven, 4).c_str(), util::Hex(d.dev, 4).c_str());
    case Lookup::IdRepository:
        if (d.usbNamespace) return L"https://usb-ids.gowdy.us/read/UD/" + v + L"/" + p;
        return L"https://pci-ids.ucw.cz/read/PC/" + v + L"/" + p;
    case Lookup::LinuxHardware:
        if (d.usbNamespace) return L"https://linux-hardware.org/?id=usb:" + v + L"-" + p;
        if (d.hasSub)
            return L"https://linux-hardware.org/?id=pci:" + v + L"-" + p + L"-" + util::Lower(util::Hex(d.subVen, 4)) + L"-" + util::Lower(util::Hex(d.subDev, 4));
        return L"https://linux-hardware.org/?id=pci:" + v + L"-" + p;
    case Lookup::WebSearch:
        return WebSearch(L"\"" + d.ShortQuery() + L"\" driver");
    case Lookup::AcpiRegistry:
        return L"https://uefi.org/PNP_ACPI_Registry";
    }
    return L"";
}

SupportTarget GetSupportTarget(const SystemInfo& si)
{
    SupportTarget t;
    std::wstring vendor = si.SupportVendor();
    std::wstring model = si.SupportModel();
    std::wstring serial = si.Serial();
    std::wstring vl = util::Lower(vendor);
    t.vendorDisplay = vendor;

    const VendorDef* def = nullptr;
    for (const auto& v : kVendors)
        if (VendorMatches(vl, v.key)) { def = &v; break; }

    std::wstring domain;
    if (def) {
        t.vendorDisplay = def->display;
        domain = def->domain;
        // the support target is a mainboard (self-built PC or desktop board) -> board template if available
        bool isBoard = si.useBoard || (!si.boardProduct.empty() && util::EqualsI(model, si.boardProduct));
        std::wstring tpl = (isBoard && def->boardUrl) ? def->boardUrl : def->url;
        if (!tpl.empty()) {
            bool needsSerial = tpl.find(L"{SERIAL}") != std::wstring::npos;
            bool needsModel = tpl.find(L"{MODEL}") != std::wstring::npos || tpl.find(L"{SLUG}") != std::wstring::npos;
            if ((!needsSerial || !serial.empty()) && (!needsModel || !model.empty())) {
                t.directUrl = Fill(tpl, vendor, model, serial);
                t.copySerial = def->copySerial && !serial.empty();
            }
        }
    }
    // user-defined templates in UnknownDevicesNG.ini take precedence
    for (const auto& u : g_settings.supportUrls) {
        if (!u.first.empty() && VendorMatches(vl, u.first)) {
            t.directUrl = Fill(u.second, vendor, model, serial);
            t.copySerial = !serial.empty() && u.second.find(L"{SERIAL}") == std::wstring::npos;
            break;
        }
    }

    std::wstring q = (domain.empty() ? vendor : L"site:" + domain) + L" " + CleanModel(model) + L" drivers";
    if (!model.empty() || !vendor.empty()) t.searchUrl = WebSearch(util::Trim(q));
    if (!si.boardProduct.empty())
        t.boardSearchUrl = WebSearch(si.boardVendor + L" " + CleanModel(si.boardProduct) + L" drivers");
    return t;
}

HRESULT SearchWindowsUpdateDrivers(std::vector<WuDriver>& out)
{
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool uninit = SUCCEEDED(hr);
    IDispatch* session = nullptr;
    hr = CoCreateInstance(kCLSID_UpdateSession, nullptr, CLSCTX_INPROC_SERVER, IID_IDispatch, (void**)&session);
    if (SUCCEEDED(hr)) {
        VARIANT appId;
        appId.vt = VT_BSTR;
        appId.bstrVal = SysAllocString(FSB_APP_NAME);
        Invoke(session, L"ClientApplicationID", DISPATCH_PROPERTYPUT, nullptr, &appId, 1);
        VariantClear(&appId);

        IDispatch* searcher = GetObj(session, L"CreateUpdateSearcher", hr, nullptr, 0, DISPATCH_METHOD);
        if (searcher) {
            VARIANT crit;
            crit.vt = VT_BSTR;
            crit.bstrVal = SysAllocString(L"IsInstalled=0 and Type='Driver'");
            IDispatch* result = GetObj(searcher, L"Search", hr, &crit, 1, DISPATCH_METHOD);
            VariantClear(&crit);
            if (result) {
                IDispatch* updates = GetObj(result, L"Updates", hr);
                if (updates) {
                    long count = GetLong(updates, L"Count");
                    for (long i = 0; i < count; ++i) {
                        VARIANT idx;
                        idx.vt = VT_I4;
                        idx.lVal = i;
                        HRESULT h2;
                        IDispatch* item = GetObj(updates, L"Item", h2, &idx, 1);
                        if (!item) continue;
                        // driver properties live on IWindowsDriverUpdate
                        IDispatch* drv = nullptr;
                        if (FAILED(item->QueryInterface(kIID_IWindowsDriverUpdate, (void**)&drv)) || !drv) { drv = item; drv->AddRef(); }
                        WuDriver w;
                        w.title = GetStr(item, L"Title");
                        w.hardwareId = GetStr(drv, L"DriverHardwareID");
                        w.model = GetStr(drv, L"DriverModel");
                        w.provider = GetStr(drv, L"DriverProvider");
                        w.driverClass = GetStr(drv, L"DriverClass");
                        w.date = GetStr(drv, L"DriverVerDate");
                        out.push_back(w);
                        drv->Release();
                        item->Release();
                    }
                    updates->Release();
                }
                result->Release();
            }
            searcher->Release();
        }
        session->Release();
    }
    if (uninit) CoUninitialize();
    return hr;
}

void DownloadIdDatabases(std::wstring& pciResult, std::wstring& usbResult)
{
    // Primary source first, mirror second. linux-usb.org is only reachable via plain HTTP,
    // so usb.ids is taken from the hwdata mirror on GitHub (HTTPS) first.
    if (!DownloadOne(L"https://pci-ids.ucw.cz/v2.2/pci.ids", L"pci.ids", "List of PCI ID", pciResult))
        DownloadOne(L"https://raw.githubusercontent.com/pciutils/pciids/master/pci.ids", L"pci.ids", "List of PCI ID", pciResult);
    if (!DownloadOne(L"https://raw.githubusercontent.com/vcrhonek/hwdata/master/usb.ids", L"usb.ids", "List of USB ID", usbResult))
        DownloadOne(L"http://www.linux-usb.org/usb.ids", L"usb.ids", "List of USB ID", usbResult);
}
