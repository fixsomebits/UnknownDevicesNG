// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - back up installed driver packages from the driver store
// Copyright (c) 2026 Markus Debus
#include "drvbackup.h"
#include "lang.h"
#include <setupapi.h>
#include <algorithm>
#include <cwctype>

namespace {

using util::WindowsDir;
using util::NativePath;

std::wstring DirOf(const std::wstring& path)
{
    size_t s = path.find_last_of(L"\\/");
    return s == std::wstring::npos ? path : path.substr(0, s);
}

std::wstring FileOf(const std::wstring& path)
{
    size_t s = path.find_last_of(L"\\/");
    return s == std::wstring::npos ? path : path.substr(s + 1);
}

// SetupGetInfDriverStoreLocationW is not declared in all SDK headers - load it dynamically
bool StoreLocationApi(const std::wstring& inf, std::wstring& out)
{
    typedef BOOL(WINAPI * PFn)(PCWSTR, PVOID, PCWSTR, PWSTR, DWORD, PDWORD);
    static PFn fn = (PFn)(void*)GetProcAddress(LoadLibraryW(L"setupapi.dll"), "SetupGetInfDriverStoreLocationW");
    if (!fn) return false;
    wchar_t buf[MAX_PATH * 2] = L"";
    DWORD req = 0;
    if (!fn(inf.c_str(), nullptr, nullptr, buf, MAX_PATH * 2, &req)) return false;
    out = buf;
    return !out.empty();
}

// Fallback: find the driver store copy whose content equals %windir%\INF\<inf>
bool StoreLocationSearch(const std::wstring& infPath, std::wstring& out)
{
    std::string ref;
    if (!util::ReadFileBytes(NativePath(infPath), ref) || ref.empty()) return false;
    std::wstring repo = NativePath(WindowsDir() + L"\\System32\\DriverStore\\FileRepository");
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((repo + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool found = false;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.') continue;
        std::wstring dir = repo + L"\\" + fd.cFileName;
        WIN32_FIND_DATAW fi;
        HANDLE hi = FindFirstFileW((dir + L"\\*.inf").c_str(), &fi);
        if (hi == INVALID_HANDLE_VALUE) continue;
        do {
            if (fi.nFileSizeHigh != 0 || fi.nFileSizeLow != ref.size()) continue;
            std::string cand;
            if (util::ReadFileBytes(dir + L"\\" + fi.cFileName, cand) && cand == ref) {
                out = WindowsDir() + L"\\System32\\DriverStore\\FileRepository\\" + fd.cFileName + L"\\" + fi.cFileName;
                found = true;
            }
        } while (!found && FindNextFileW(hi, &fi));
        FindClose(hi);
    } while (!found && FindNextFileW(h, &fd));
    FindClose(h);
    return found;
}

std::wstring InfField(HINF inf, const wchar_t* section, const wchar_t* key, DWORD field)
{
    INFCONTEXT ctx;
    if (!SetupFindFirstLineW(inf, section, key, &ctx)) return L"";
    wchar_t buf[512] = L"";
    if (!SetupGetStringFieldW(&ctx, field, buf, 512, nullptr)) return L"";
    return util::Trim(buf);
}

void ReadInfVersion(DriverPackage& p)
{
    HINF inf = SetupOpenInfFileW(NativePath(p.storeInf).c_str(), nullptr, INF_STYLE_WIN4, nullptr);
    if (inf == INVALID_HANDLE_VALUE) return;
    if (p.provider.empty()) p.provider = InfField(inf, L"Version", L"Provider", 1);
    if (p.className.empty()) p.className = InfField(inf, L"Version", L"Class", 1);
    if (p.date.empty() || p.version.empty()) {
        std::wstring d = InfField(inf, L"Version", L"DriverVer", 1);   // MM/DD/YYYY
        std::wstring v = InfField(inf, L"Version", L"DriverVer", 2);
        auto parts = util::Split(d, L'/');
        if (p.date.empty() && parts.size() == 3)
            p.date = util::Format(L"%ls-%02d-%02d", parts[2].c_str(), _wtoi(parts[0].c_str()), _wtoi(parts[1].c_str()));
        if (p.version.empty()) p.version = v;
    }
    SetupCloseInfFile(inf);
}

std::wstring SafeName(const std::wstring& s, size_t maxLen)
{
    std::wstring r;
    for (wchar_t c : s) {
        if (std::iswalnum(c) || c == L'.' || c == L'-' || c == L'_') r += c;
        else if (c == L' ' || c == L'/' || c == L'\\' || c == L',' || c == L'&' || c == L'(' || c == L')') {
            if (!r.empty() && r.back() != L'_') r += L'_';
        }
    }
    while (!r.empty() && (r.back() == L'_' || r.back() == L'.')) r.pop_back();
    if (r.size() > maxLen) r.resize(maxLen);
    return r.empty() ? L"driver" : r;
}

std::wstring PackageFolderName(const DriverPackage& p)
{
    std::wstring base = FileOf(p.originalInf.empty() ? p.publishedInf : p.originalInf);
    size_t dot = base.find_last_of(L'.');
    if (dot != std::wstring::npos) base.resize(dot);
    return SafeName((p.className.empty() ? L"" : p.className + L"_") + (p.provider.empty() ? L"" : p.provider + L"_") + base +
                    (p.version.empty() ? L"" : L"_" + p.version), 100);
}

bool CopyTree(const std::wstring& src, const std::wstring& dst, std::wstring& error)
{
    if (!CreateDirectoryW(dst.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) {
        error = TF(S::E_CopyFailed, GetLastError(), dst.c_str());
        return false;
    }
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((src + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) { error = TF(S::E_CopyFailed, GetLastError(), src.c_str()); return false; }
    bool ok = true;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        std::wstring s = src + L"\\" + fd.cFileName, d = dst + L"\\" + fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!CopyTree(s, d, error)) ok = false;
        } else if (!CopyFileW(s.c_str(), d.c_str(), FALSE)) {
            error = TF(S::E_CopyFailed, GetLastError(), s.c_str());
            ok = false;
        } else {
            // driver store files are read-only; the copy should be deletable
            SetFileAttributesW(d.c_str(), FILE_ATTRIBUTE_NORMAL);
        }
    } while (ok && FindNextFileW(h, &fd));
    FindClose(h);
    return ok;
}

const char* kInstallCmd =
    "@echo off\r\n"
    "rem UnknownDevicesNG - installs all driver packages in this folder\r\n"
    "rem Requires Windows 10 version 1607 or newer and administrator rights.\r\n"
    "setlocal\r\n"
    "net session >nul 2>&1\r\n"
    "if not errorlevel 1 goto admin\r\n"
    "echo Requesting administrator rights ...\r\n"
    "powershell -NoProfile -Command \"Start-Process -Verb RunAs -FilePath '%~f0'\"\r\n"
    "exit /b\r\n"
    ":admin\r\n"
    "echo Installing driver packages from \"%~dp0\" ...\r\n"
    "echo.\r\n"
    "pnputil /add-driver \"%~dp0*.inf\" /subdirs /install\r\n"
    "echo.\r\n"
    "echo Done. A restart may be required for some devices.\r\n"
    "pause\r\n";

} // namespace

bool ResolveDriverPackage(const std::wstring& publishedInfIn, DriverPackage& pkg, std::wstring& error)
{
    std::wstring published = FileOf(publishedInfIn);
    pkg.publishedInf = published;
    pkg.inbox = !util::StartsWithI(published, L"oem");
    std::wstring infPath = WindowsDir() + L"\\INF\\" + published;
    std::wstring store;
    if (!StoreLocationApi(infPath, store) && !StoreLocationApi(published, store) && !StoreLocationSearch(infPath, store)) {
        error = T(S::E_StoreNotFound);
        return false;
    }
    pkg.storeInf = store;
    pkg.storeDir = DirOf(store);
    pkg.originalInf = FileOf(store);
    DWORD a = GetFileAttributesW(NativePath(pkg.storeDir).c_str());
    if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY)) {
        error = T(S::E_StoreNotFound);
        return false;
    }
    ReadInfVersion(pkg);
    return true;
}

bool PackageForDevice(const DeviceInfo& d, DriverPackage& pkg, std::wstring& error)
{
    if (d.driverInf.empty()) { error = T(S::G_NoDriver); return false; }
    pkg = DriverPackage();
    pkg.provider = d.driverProvider;
    pkg.version = d.driverVersion;
    pkg.date = d.driverDate;
    pkg.className = d.className;
    if (!ResolveDriverPackage(d.driverInf, pkg, error)) return false;
    pkg.usedBy.push_back(d.DisplayName() + L"  [" + d.PrimaryId() + L"]");
    return true;
}

std::vector<DriverPackage> CollectThirdPartyPackages(const std::vector<DeviceInfo>& devices, std::vector<std::wstring>& errors)
{
    std::vector<DriverPackage> list;
    std::wstring infDir = WindowsDir() + L"\\INF";
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((infDir + L"\\oem*.inf").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return list;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        DriverPackage p;
        std::wstring err;
        for (auto& d : devices) {
            if (!util::EqualsI(d.driverInf, fd.cFileName)) continue;
            if (p.provider.empty()) { p.provider = d.driverProvider; p.version = d.driverVersion; p.date = d.driverDate; p.className = d.className; }
            p.usedBy.push_back(d.DisplayName() + L"  [" + d.PrimaryId() + L"]");
        }
        if (ResolveDriverPackage(fd.cFileName, p, err)) list.push_back(p);
        else errors.push_back(std::wstring(fd.cFileName) + L": " + err);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(list.begin(), list.end(), [](const DriverPackage& a, const DriverPackage& b) {
        int c = _wcsicmp(a.className.c_str(), b.className.c_str());
        return c != 0 ? c < 0 : _wcsicmp(a.provider.c_str(), b.provider.c_str()) < 0;
    });
    return list;
}

BackupResult BackupPackages(const std::vector<DriverPackage>& packages, const std::wstring& targetParent,
                            const SystemInfo& si, const std::function<void(int, int, const std::wstring&)>& progress)
{
    BackupResult r;
    std::wstring base = targetParent + L"\\UnknownDevicesNG_Drivers_" + SafeName(util::ComputerName(), 40) + L"_" + util::TodayIso();
    std::wstring folder = base;
    for (int n = 2; GetFileAttributesW(folder.c_str()) != INVALID_FILE_ATTRIBUTES; ++n) folder = base + util::Format(L"_%d", n);
    if (!CreateDirectoryW(folder.c_str(), nullptr)) {
        r.errors.push_back(TF(S::E_CopyFailed, GetLastError(), folder.c_str()));
        r.failed = (int)packages.size();
        return r;
    }
    r.folder = folder;

    std::wstring info;
    info += std::wstring(T(S::DI_Header)) + L" - " + FSB_APP_NAME + L" " + FSB_APP_VERSION + L"\r\n";
    info += std::wstring(T(S::DI_Created)) + L": " + util::NowIso() + L"\r\n\r\n";
    info += std::wstring(T(S::DI_Source)) + L":\r\n" + si.ToText() + L"\r\n";
    info += std::wstring(T(S::DI_HowTo)) + L"\r\n\r\n";
    info += std::wstring(T(S::DI_Packages)) + L"\r\n" + std::wstring(60, L'-') + L"\r\n";

    std::vector<std::wstring> usedNames;
    int total = (int)packages.size();
    for (int i = 0; i < total; ++i) {
        const DriverPackage& p = packages[(size_t)i];
        if (progress) progress(i, total, p.provider + L" " + p.originalInf);
        std::wstring name = PackageFolderName(p), unique = name;
        for (int n = 2; std::find(usedNames.begin(), usedNames.end(), util::Lower(unique)) != usedNames.end(); ++n)
            unique = name + util::Format(L"_%d", n);
        usedNames.push_back(util::Lower(unique));
        std::wstring err;
        bool ok = CopyTree(NativePath(p.storeDir), folder + L"\\" + unique, err);
        if (ok) ++r.saved;
        else { ++r.failed; r.errors.push_back(p.originalInf + L": " + err); }

        info += unique + (ok ? L"" : L"   ** " + err) + L"\r\n";
        info += util::Format(L"  %-18ls", T(S::DI_Inf)) + p.originalInf + (p.publishedInf.empty() ? L"" : L"  (" + p.publishedInf + L")") + L"\r\n";
        if (!p.className.empty()) info += util::Format(L"  %-18ls", T(S::C_Class)) + p.className + L"\r\n";
        if (!p.provider.empty()) info += util::Format(L"  %-18ls", T(S::C_DrvProvider)) + p.provider + L"\r\n";
        if (!p.version.empty()) info += util::Format(L"  %-18ls", T(S::C_DrvVersion)) + p.version +
                                        (p.date.empty() ? L"" : L"  (" + p.date + L")") + L"\r\n";
        if (p.usedBy.empty()) info += util::Format(L"  %-18ls", T(S::DI_UsedBy)) + T(S::DI_NotInUse) + L"\r\n";
        for (size_t k = 0; k < p.usedBy.size(); ++k)
            info += util::Format(L"  %-18ls", k == 0 ? T(S::DI_UsedBy) : L"") + p.usedBy[k] + L"\r\n";
        info += L"\r\n";
    }
    if (progress) progress(total, total, L"");

    util::WriteFileUtf8(folder + L"\\DriverInfo.txt", info, true);
    HANDLE h = CreateFileW((folder + L"\\Install-Drivers.cmd").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD wr;
        WriteFile(h, kInstallCmd, (DWORD)strlen(kInstallCmd), &wr, nullptr);
        CloseHandle(h);
    }
    return r;
}
