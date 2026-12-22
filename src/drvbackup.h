// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - back up installed driver packages from the driver store
// Copyright (c) 2026 Markus Debus
#pragma once
#include "common.h"
#include "devices.h"
#include "sysinfo.h"
#include <functional>

struct DriverPackage {
    std::wstring publishedInf;   // name in %windir%\INF, e.g. oem12.inf
    std::wstring storeInf;       // full path of the INF in the driver store
    std::wstring storeDir;       // driver store folder = complete driver package
    std::wstring originalInf;    // original INF name, e.g. rt640x64.inf
    std::wstring provider, version, date, className;
    bool inbox = false;          // part of Windows (not an oem*.inf)
    std::vector<std::wstring> usedBy;   // "device name  [hardware ID]"
};

// Locate the driver store folder of an installed INF (oemNN.inf or inbox INF name)
bool ResolveDriverPackage(const std::wstring& publishedInf, DriverPackage& pkg, std::wstring& error);

// Package used by a device (fills usedBy with this device)
bool PackageForDevice(const DeviceInfo& d, DriverPackage& pkg, std::wstring& error);

// All third-party packages (%windir%\INF\oem*.inf), with the devices that use them
std::vector<DriverPackage> CollectThirdPartyPackages(const std::vector<DeviceInfo>& devices, std::vector<std::wstring>& errors);

// Creates <targetParent>\UnknownDevicesNG_Drivers_<PC>_<date>[_n] and copies the packages into it.
// progress(done, total, currentName) is called from the calling thread.
struct BackupResult {
    std::wstring folder;
    int saved = 0, failed = 0;
    std::vector<std::wstring> errors;
};
BackupResult BackupPackages(const std::vector<DriverPackage>& packages, const std::wstring& targetParent,
                            const SystemInfo& si, const std::function<void(int, int, const std::wstring&)>& progress);
