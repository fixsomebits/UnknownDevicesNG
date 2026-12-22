// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - device enumeration (SetupAPI / Configuration Manager)
// Copyright (c) 2026 Markus Debus
#pragma once
#include "common.h"
#include "hwid.h"

enum class DevState { Ok = 0, Generic = 1, Problem = 2, Disabled = 3, NotPresent = 4 };

struct DeviceInfo {
    std::wstring instanceId;
    std::wstring name;              // friendly name or description
    std::wstring className;
    GUID classGuid{};
    bool hasClassGuid = false;
    std::wstring manufacturer;      // from the driver INF ("(Standard system devices)" etc.)
    std::wstring service;
    std::wstring location;
    std::vector<std::wstring> hardwareIds, compatibleIds;
    std::wstring driverProvider, driverVersion, driverDate, driverInf, driverDesc;

    bool present = true;
    ULONG status = 0, problem = 0;
    DevState state = DevState::Ok;
    std::wstring genericReason;     // set for DevState::Generic

    DecodedId decoded;              // best decode of the hardware IDs
    std::vector<std::wstring> wuOffers;   // drivers offered by Windows Update for this device

    std::wstring StatusText() const;
    std::wstring DisplayName() const;
    std::wstring PrimaryId() const { return hardwareIds.empty() ? (compatibleIds.empty() ? instanceId : compatibleIds[0]) : hardwareIds[0]; }
    bool NeedsAttention() const { return state == DevState::Problem || state == DevState::Generic; }
};

std::vector<DeviceInfo> EnumerateDevices(bool includeNotPresent);

// Detailed multi-line description for the detail pane and the text report
std::wstring DeviceDetails(const DeviceInfo& d, const std::wstring& supportVendor);
