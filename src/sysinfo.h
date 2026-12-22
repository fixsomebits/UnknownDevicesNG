// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - computer / mainboard identification (SMBIOS)
// Copyright (c) 2026 Markus Debus
#pragma once
#include "common.h"

struct SystemInfo {
    std::wstring sysVendor, sysProduct, sysVersion, sysSerial, sysSku, sysFamily;
    std::wstring boardVendor, boardProduct, boardVersion, boardSerial;
    std::wstring biosVendor, biosVersion, biosDate;
    int chassisType = 0;
    std::wstring osName;
    bool isVirtual = false;
    bool useBoard = false;          // system strings are placeholders -> use the mainboard for support

    std::wstring FormFactor() const;
    std::wstring ModelName() const;     // friendly computer model
    std::wstring SupportVendor() const; // manufacturer whose support page is relevant
    std::wstring SupportModel() const;  // model name to search for
    std::wstring Serial() const;        // serial number / service tag of the relevant product
    std::wstring ComputerLine() const;
    std::wstring BoardLine() const;
    std::wstring ToText() const;        // several lines (clipboard / reports)
};

SystemInfo ReadSystemInfo();
bool IsPlaceholder(const std::wstring& s);
