// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - small helper functions
// Copyright (c) 2026 Markus Debus
#include "common.h"
#include <shellapi.h>
#include <shlobj.h>
#include <cstdarg>
#include <cwctype>
#include <algorithm>

namespace util {

std::wstring Upper(std::wstring s)
{
    for (auto& c : s) c = (wchar_t)std::towupper(c);
    return s;
}

std::wstring Lower(std::wstring s)
{
    for (auto& c : s) c = (wchar_t)std::towlower(c);
    return s;
}

std::wstring Trim(const std::wstring& s)
{
    size_t b = 0, e = s.size();
    while (b < e && (std::iswspace(s[b]) || s[b] == 0)) ++b;
    while (e > b && (std::iswspace(s[e - 1]) || s[e - 1] == 0)) --e;
    return s.substr(b, e - b);
}

bool StartsWithI(const std::wstring& s, const std::wstring& prefix)
{
    if (prefix.size() > s.size()) return false;
    return _wcsnicmp(s.c_str(), prefix.c_str(), prefix.size()) == 0;
}

bool EndsWithI(const std::wstring& s, const std::wstring& suffix)
{
    if (suffix.size() > s.size()) return false;
    return _wcsicmp(s.c_str() + (s.size() - suffix.size()), suffix.c_str()) == 0;
}

bool ContainsI(const std::wstring& s, const std::wstring& sub)
{
    if (sub.empty()) return true;
    return Upper(s).find(Upper(sub)) != std::wstring::npos;
}

bool EqualsI(const std::wstring& a, const std::wstring& b)
{
    return _wcsicmp(a.c_str(), b.c_str()) == 0;
}

std::wstring Format(const wchar_t* fmt, ...)
{
    wchar_t buf[2048];
    va_list ap;
    va_start(ap, fmt);
    int n = _vsnwprintf(buf, 2047, fmt, ap);
    va_end(ap);
    if (n < 0) n = 2047;
    buf[n] = 0;
    return buf;
}

std::wstring Utf8ToWide(const char* s, size_t len)
{
    if (!len) return L"";
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, (int)len, nullptr, 0);
    UINT cp = CP_UTF8;
    DWORD flags = MB_ERR_INVALID_CHARS;
    if (n <= 0) { cp = 1252; flags = 0; n = MultiByteToWideChar(cp, 0, s, (int)len, nullptr, 0); }
    if (n <= 0) return L"";
    std::wstring w((size_t)n, L'\0');
    MultiByteToWideChar(cp, flags, s, (int)len, &w[0], n);
    return w;
}

std::wstring Utf8ToWide(const std::string& s) { return Utf8ToWide(s.data(), s.size()); }

std::string WideToUtf8(const std::wstring& s)
{
    if (s.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    std::string r((size_t)n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), &r[0], n, nullptr, nullptr);
    return r;
}

bool IsHex(const std::wstring& s)
{
    if (s.empty()) return false;
    for (wchar_t c : s) if (!std::iswxdigit(c)) return false;
    return true;
}

bool ParseHex(const std::wstring& s, uint32_t& out)
{
    if (!IsHex(s) || s.size() > 8) return false;
    out = (uint32_t)wcstoul(s.c_str(), nullptr, 16);
    return true;
}

std::wstring Hex(uint32_t v, int digits)
{
    wchar_t buf[16];
    _snwprintf(buf, 15, L"%0*X", digits, v);
    buf[15] = 0;
    return buf;
}

std::vector<std::wstring> Split(const std::wstring& s, wchar_t sep)
{
    std::vector<std::wstring> r;
    size_t start = 0;
    for (;;) {
        size_t p = s.find(sep, start);
        if (p == std::wstring::npos) { r.push_back(s.substr(start)); break; }
        r.push_back(s.substr(start, p - start));
        start = p + 1;
    }
    return r;
}

std::wstring ReplaceAll(std::wstring s, const std::wstring& from, const std::wstring& to)
{
    if (from.empty()) return s;
    size_t p = 0;
    while ((p = s.find(from, p)) != std::wstring::npos) {
        s.replace(p, from.size(), to);
        p += to.size();
    }
    return s;
}

std::wstring UrlEncode(const std::wstring& s)
{
    std::string u = WideToUtf8(s);
    std::wstring r;
    for (unsigned char c : u) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.' || c == '~')
            r += (wchar_t)c;
        else if (c == ' ')
            r += L"%20";
        else
            r += Format(L"%%%02X", c);
    }
    return r;
}

std::wstring HtmlEscape(const std::wstring& s)
{
    std::wstring r;
    r.reserve(s.size() + 16);
    for (wchar_t c : s) {
        switch (c) {
        case L'&': r += L"&amp;"; break;
        case L'<': r += L"&lt;"; break;
        case L'>': r += L"&gt;"; break;
        case L'"': r += L"&quot;"; break;
        case L'\n': r += L"<br>"; break;
        case L'\r': break;
        default: r += c;
        }
    }
    return r;
}

std::wstring CsvField(const std::wstring& s, wchar_t sep)
{
    bool quote = s.find(sep) != std::wstring::npos || s.find(L'"') != std::wstring::npos ||
                 s.find(L'\n') != std::wstring::npos;
    if (!quote) return s;
    return L"\"" + ReplaceAll(s, L"\"", L"\"\"") + L"\"";
}

std::wstring Join(const std::vector<std::wstring>& v, const std::wstring& sep)
{
    std::wstring r;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) r += sep;
        r += v[i];
    }
    return r;
}

std::wstring ExePath()
{
    wchar_t buf[MAX_PATH * 2];
    DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH * 2);
    return std::wstring(buf, n);
}

std::wstring ExeDir()
{
    std::wstring p = ExePath();
    size_t s = p.find_last_of(L"\\/");
    return s == std::wstring::npos ? L"." : p.substr(0, s);
}

std::wstring LocalDataDir()
{
    wchar_t buf[MAX_PATH];
    std::wstring dir;
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, buf)))
        dir = std::wstring(buf) + L"\\" FSB_APP_NAME;
    else
        dir = ExeDir();
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir;
}

bool FileExists(const std::wstring& path)
{
    DWORD a = GetFileAttributesW(path.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

bool ReadFileBytes(const std::wstring& path, std::string& out)
{
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz{};
    if (!GetFileSizeEx(h, &sz) || sz.QuadPart > 64LL * 1024 * 1024) { CloseHandle(h); return false; }
    out.resize((size_t)sz.QuadPart);
    DWORD rd = 0;
    BOOL ok = out.empty() ? TRUE : ReadFile(h, &out[0], (DWORD)out.size(), &rd, nullptr);
    CloseHandle(h);
    if (!ok) return false;
    out.resize(rd);
    return true;
}

bool WriteFileUtf8(const std::wstring& path, const std::wstring& text, bool bom)
{
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    std::string data = WideToUtf8(text);
    DWORD wr = 0;
    BOOL ok = TRUE;
    if (bom) ok = WriteFile(h, "\xEF\xBB\xBF", 3, &wr, nullptr);
    if (ok && !data.empty()) ok = WriteFile(h, data.data(), (DWORD)data.size(), &wr, nullptr);
    CloseHandle(h);
    return ok != FALSE;
}

bool IsDirWritable(const std::wstring& dir)
{
    std::wstring probe = dir + L"\\~fsbud_write_test.tmp";
    HANDLE h = CreateFileW(probe.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    CloseHandle(h);
    return true;
}

bool AppendFileUtf8(const std::wstring& path, const std::wstring& text)
{
    HANDLE h = CreateFileW(path.c_str(), FILE_APPEND_DATA, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    std::string data = WideToUtf8(text);
    DWORD wr = 0;
    BOOL ok = data.empty() ? TRUE : WriteFile(h, data.data(), (DWORD)data.size(), &wr, nullptr);
    CloseHandle(h);
    return ok != FALSE;
}

std::wstring WindowsDir()
{
    wchar_t buf[MAX_PATH];
    UINT n = GetWindowsDirectoryW(buf, MAX_PATH);
    return n ? std::wstring(buf, n) : L"C:\\Windows";
}

static bool IsWow64Process32()
{
    BOOL wow = FALSE;
    typedef BOOL(WINAPI * PIsWow64Process)(HANDLE, PBOOL);
    auto fn = (PIsWow64Process)(void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "IsWow64Process");
    return fn && fn(GetCurrentProcess(), &wow) && wow;
}

std::wstring NativePath(const std::wstring& p)
{
    static const bool wow = IsWow64Process32();
    if (!wow) return p;
    std::wstring sys32 = WindowsDir() + L"\\System32\\";
    if (StartsWithI(p, sys32)) return WindowsDir() + L"\\Sysnative\\" + p.substr(sys32.size());
    return p;
}

std::wstring ConsoleBytesToWide(const std::string& bytes)
{
    if (bytes.empty()) return L"";
    if (bytes.size() >= 2 && (unsigned char)bytes[0] == 0xFF && (unsigned char)bytes[1] == 0xFE)
        return std::wstring((const wchar_t*)(bytes.data() + 2), (bytes.size() - 2) / sizeof(wchar_t));
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(), (int)bytes.size(), nullptr, 0);
    UINT cp = n > 0 ? CP_UTF8 : CP_OEMCP;
    n = MultiByteToWideChar(cp, 0, bytes.data(), (int)bytes.size(), nullptr, 0);
    std::wstring w((size_t)std::max(0, n), L'\0');
    if (n > 0) MultiByteToWideChar(cp, 0, bytes.data(), (int)bytes.size(), &w[0], n);
    return w;
}

bool CopyToClipboard(HWND owner, const std::wstring& text)
{
    if (!OpenClipboard(owner)) return false;
    EmptyClipboard();
    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, bytes);
    bool ok = false;
    if (hg) {
        void* p = GlobalLock(hg);
        memcpy(p, text.c_str(), bytes);
        GlobalUnlock(hg);
        ok = SetClipboardData(CF_UNICODETEXT, hg) != nullptr;
        if (!ok) GlobalFree(hg);
    }
    CloseClipboard();
    return ok;
}

void OpenUrl(const std::wstring& url)
{
    ShellExecuteW(nullptr, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

std::wstring ComputerName()
{
    wchar_t buf[MAX_COMPUTERNAME_LENGTH + 2];
    DWORD n = MAX_COMPUTERNAME_LENGTH + 1;
    if (!GetComputerNameW(buf, &n)) return L"PC";
    return std::wstring(buf, n);
}

std::wstring TodayIso()
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    return Format(L"%04u-%02u-%02u", st.wYear, st.wMonth, st.wDay);
}

std::wstring NowIso()
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    return Format(L"%04u-%02u-%02u %02u:%02u", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
}

} // namespace util
