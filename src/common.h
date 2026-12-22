// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - find devices without (proper) drivers and identify them
// Copyright (c) 2026 Markus Debus
// See LICENSE and NOTICE for details.
#pragma once

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601   // Windows 7 and newer
#endif

#include <windows.h>
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <cstdint>

#define FSB_APP_NAME     L"UnknownDevicesNG"
#define FSB_APP_VERSION  L"2.2.4"
#define FSB_APP_URL      L"https://github.com/fixsomebits/UnknownDevicesNG"

namespace util {

std::wstring Upper(std::wstring s);
std::wstring Lower(std::wstring s);
std::wstring Trim(const std::wstring& s);
bool StartsWithI(const std::wstring& s, const std::wstring& prefix);
bool EndsWithI(const std::wstring& s, const std::wstring& suffix);
bool ContainsI(const std::wstring& s, const std::wstring& sub);
bool EqualsI(const std::wstring& a, const std::wstring& b);
std::wstring Format(const wchar_t* fmt, ...);
std::wstring Utf8ToWide(const char* s, size_t len);
std::wstring Utf8ToWide(const std::string& s);
std::string  WideToUtf8(const std::wstring& s);
bool IsHex(const std::wstring& s);
bool ParseHex(const std::wstring& s, uint32_t& out);
std::wstring Hex(uint32_t v, int digits);          // upper case, zero padded
std::vector<std::wstring> Split(const std::wstring& s, wchar_t sep);
std::wstring ReplaceAll(std::wstring s, const std::wstring& from, const std::wstring& to);
std::wstring UrlEncode(const std::wstring& s);
std::wstring HtmlEscape(const std::wstring& s);
std::wstring CsvField(const std::wstring& s, wchar_t sep);
std::wstring Join(const std::vector<std::wstring>& v, const std::wstring& sep);

std::wstring ExePath();
std::wstring ExeDir();
std::wstring LocalDataDir();                       // %LOCALAPPDATA%\UnknownDevicesNG (created on demand)
bool FileExists(const std::wstring& path);
bool ReadFileBytes(const std::wstring& path, std::string& out);
bool WriteFileUtf8(const std::wstring& path, const std::wstring& text, bool bom);
bool IsDirWritable(const std::wstring& dir);
bool AppendFileUtf8(const std::wstring& path, const std::wstring& text);
std::wstring WindowsDir();
// A 32-bit process on 64-bit Windows sees SysWOW64 instead of System32: map to Sysnative
std::wstring NativePath(const std::wstring& path);
// console output of tools (UTF-8 if valid, otherwise OEM code page)
std::wstring ConsoleBytesToWide(const std::string& bytes);

bool CopyToClipboard(HWND owner, const std::wstring& text);
void OpenUrl(const std::wstring& url);
std::wstring ComputerName();
std::wstring TodayIso();                           // YYYY-MM-DD
std::wstring NowIso();                             // YYYY-MM-DD HH:MM

} // namespace util
