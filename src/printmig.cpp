// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - Windows printer migration (PrintBrm.exe / PrintBrmUi.exe)
// Copyright (c) 2026 Markus Debus
#include "printmig.h"
#include <shellapi.h>
#include <cwctype>

namespace {

const char* kRestoreCmd =
    "@echo off\r\n"
    "rem UnknownDevicesNG - restores the printers (queues, ports, settings, drivers) saved in Printers.printerExport\r\n"
    "rem Uses the Windows printer migration (PrintBrm.exe), which is not available in Windows Home editions.\r\n"
    "setlocal\r\n"
    "net session >nul 2>&1\r\n"
    "if not errorlevel 1 goto admin\r\n"
    "echo Requesting administrator rights ...\r\n"
    "powershell -NoProfile -Command \"Start-Process -Verb RunAs -FilePath '%~f0'\"\r\n"
    "exit /b\r\n"
    ":admin\r\n"
    "set \"PRINTBRM=%WINDIR%\\System32\\spool\\tools\\PrintBrm.exe\"\r\n"
    "if not exist \"%PRINTBRM%\" set \"PRINTBRM=%WINDIR%\\Sysnative\\spool\\tools\\PrintBrm.exe\"\r\n"
    "if exist \"%PRINTBRM%\" goto run\r\n"
    "echo PrintBrm.exe was not found - the printer migration is not available on this Windows edition.\r\n"
    "pause\r\n"
    "exit /b 1\r\n"
    ":run\r\n"
    "echo Restoring printers from \"%~dp0Printers.printerExport\" ...\r\n"
    "echo.\r\n"
    "\"%PRINTBRM%\" -r -f \"%~dp0Printers.printerExport\"\r\n"
    "echo.\r\n"
    "echo Done. Please check the printers and print a test page.\r\n"
    "pause\r\n";

std::wstring SafeName(const std::wstring& s)
{
    std::wstring r;
    for (wchar_t c : s) r += (std::iswalnum(c) || c == L'-' || c == L'_') ? c : L'_';
    return r.empty() ? L"PC" : r;
}

} // namespace

std::wstring PrintBrmPath()
{
    std::wstring p = util::NativePath(util::WindowsDir() + L"\\System32\\spool\\tools\\PrintBrm.exe");
    return util::FileExists(p) ? p : L"";
}

std::wstring PrintBrmUiPath()
{
    std::wstring p = util::NativePath(util::WindowsDir() + L"\\System32\\PrintBrmUi.exe");
    return util::FileExists(p) ? p : L"";
}

bool PrintMigAvailable() { return !PrintBrmPath().empty(); }

bool LaunchPrintMigWizard(HWND owner)
{
    std::wstring ui = PrintBrmUiPath();
    if (ui.empty()) return false;
    return (INT_PTR)ShellExecuteW(owner, L"open", ui.c_str(), nullptr, nullptr, SW_SHOWNORMAL) > 32;
}

std::wstring PrintMigResult::LogTail(size_t maxLines) const
{
    std::vector<std::wstring> lines;
    for (auto& l : util::Split(util::ReplaceAll(log, L"\r", L""), L'\n')) {
        std::wstring t = util::Trim(l);
        if (!t.empty()) lines.push_back(t);
    }
    size_t start = lines.size() > maxLines ? lines.size() - maxLines : 0;
    std::wstring r;
    if (start > 0) r += L"...\n";
    for (size_t i = start; i < lines.size(); ++i) r += lines[i] + L"\n";
    return r;
}

PrintMigResult RunPrintBrm(HWND owner, const std::wstring& args, const std::wstring& logFile)
{
    PrintMigResult r;
    r.logFile = logFile;
    std::wstring exe = PrintBrmPath();
    if (exe.empty()) { r.startError = ERROR_FILE_NOT_FOUND; return r; }

    // cmd.exe redirects the console output of PrintBrm into the log file (an elevated process cannot be piped)
    wchar_t sysDir[MAX_PATH];
    GetSystemDirectoryW(sysDir, MAX_PATH);
    std::wstring cmd = std::wstring(sysDir) + L"\\cmd.exe";
    std::wstring params = L"/c \"\"" + exe + L"\" " + args + L" > \"" + logFile + L"\" 2>&1\"";

    SHELLEXECUTEINFOW sei{};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
    sei.hwnd = owner;
    sei.lpVerb = L"runas";
    sei.lpFile = cmd.c_str();
    sei.lpParameters = params.c_str();
    sei.nShow = SW_HIDE;
    if (!ShellExecuteExW(&sei)) {
        r.startError = GetLastError();
        r.cancelled = (r.startError == ERROR_CANCELLED);
        return r;
    }
    r.started = true;
    if (sei.hProcess) {
        WaitForSingleObject(sei.hProcess, INFINITE);
        DWORD code = (DWORD)-1;
        GetExitCodeProcess(sei.hProcess, &code);
        r.exitCode = code;
        CloseHandle(sei.hProcess);
    }
    std::string raw;
    if (util::ReadFileBytes(logFile, raw)) r.log = util::ConsoleBytesToWide(raw);
    return r;
}

std::wstring CreatePrinterBackupFolder(const std::wstring& parent)
{
    std::wstring base = parent + L"\\UnknownDevicesNG_Printers_" + SafeName(util::ComputerName()) + L"_" + util::TodayIso();
    std::wstring folder = base;
    for (int n = 2; GetFileAttributesW(folder.c_str()) != INVALID_FILE_ATTRIBUTES; ++n) folder = base + util::Format(L"_%d", n);
    if (!CreateDirectoryW(folder.c_str(), nullptr)) return L"";
    return folder;
}

PrintMigResult BackupPrinters(HWND owner, const std::wstring& folder, std::wstring& exportFile)
{
    exportFile = folder + L"\\Printers.printerExport";
    PrintMigResult r = RunPrintBrm(owner, L"-b -f \"" + exportFile + L"\"", folder + L"\\PrintBrm.log");
    if (r.Ok()) {
        HANDLE h = CreateFileW((folder + L"\\Restore-Printers.cmd").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                               FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            DWORD wr;
            WriteFile(h, kRestoreCmd, (DWORD)strlen(kRestoreCmd), &wr, nullptr);
            CloseHandle(h);
        }
    }
    return r;
}

PrintMigResult RestorePrinters(HWND owner, const std::wstring& exportFile, bool overwrite)
{
    std::wstring log = util::LocalDataDir() + L"\\PrintBrm_restore_" + util::TodayIso() + L".log";
    return RunPrintBrm(owner, L"-r -f \"" + exportFile + L"\"" + (overwrite ? L" -o force" : L""), log);
}
