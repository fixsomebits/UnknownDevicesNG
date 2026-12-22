// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - Windows printer migration (PrintBrm.exe / PrintBrmUi.exe)
// Copyright (c) 2026 Markus Debus
#pragma once
#include "common.h"

// PrintBrm.exe / PrintBrmUi.exe are part of Windows Pro/Enterprise/Education, not of Home editions
std::wstring PrintBrmPath();      // empty if not available
std::wstring PrintBrmUiPath();    // empty if not available
bool PrintMigAvailable();

bool LaunchPrintMigWizard(HWND owner);

struct PrintMigResult {
    bool started = false;
    bool cancelled = false;       // UAC prompt declined
    DWORD startError = 0;
    DWORD exitCode = (DWORD)-1;
    std::wstring log;             // console output of PrintBrm
    std::wstring logFile;
    bool Ok() const { return started && exitCode == 0; }
    std::wstring LogTail(size_t maxLines) const;
};

// Runs PrintBrm.exe with administrator rights (UAC prompt if necessary) and waits for it.
// The console output is written to logFile.
PrintMigResult RunPrintBrm(HWND owner, const std::wstring& args, const std::wstring& logFile);

// Back up all printers to <folder>\Printers.printerExport (+ PrintBrm.log, Restore-Printers.cmd)
PrintMigResult BackupPrinters(HWND owner, const std::wstring& folder, std::wstring& exportFile);

// Restore printers from a .printerExport file
PrintMigResult RestorePrinters(HWND owner, const std::wstring& exportFile, bool overwrite);

// Creates <parent>\UnknownDevicesNG_Printers_<PC>_<date>[_n]
std::wstring CreatePrinterBackupFolder(const std::wstring& parent);
