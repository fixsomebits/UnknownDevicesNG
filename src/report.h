// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - reports (HTML / text / CSV)
// Copyright (c) 2026 Markus Debus
#pragma once
#include "common.h"
#include "devices.h"
#include "sysinfo.h"

enum class ReportFormat { Html, Text, Csv };

ReportFormat ReportFormatFromPath(const std::wstring& path);
std::wstring BuildReport(const std::vector<DeviceInfo>& devices, const SystemInfo& si, const std::wstring& supportVendor,
                         ReportFormat fmt, bool includeAll);
bool SaveReport(const std::wstring& path, const std::vector<DeviceInfo>& devices, const SystemInfo& si,
                const std::wstring& supportVendor, bool includeAll);
