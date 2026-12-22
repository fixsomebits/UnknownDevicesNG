// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - online services, support links, settings, Windows Update
// Copyright (c) 2026 Markus Debus
#pragma once
#include "common.h"
#include "hwid.h"
#include "sysinfo.h"

// ---- settings (optional UnknownDevicesNG.ini next to the program) ----------
struct Settings {
    std::wstring language;      // "" or "auto" = Windows language, otherwise a code (en, de, ...)
    std::wstring searchUrl;     // web search template, {Q} = query
    std::vector<std::pair<std::wstring, std::wstring>> supportUrls;   // vendor key -> URL template
};
extern Settings g_settings;
void LoadSettings();
void SaveLanguageSetting(const std::wstring& code);   // "auto" or a language code

// ---- online lookups for a decoded hardware ID --------------------------------
enum class Lookup { CatalogFull, CatalogShort, DeviceHunt, IdRepository, LinuxHardware, WebSearch, AcpiRegistry };
bool LookupAvailable(const DecodedId& d, Lookup what);
std::wstring LookupUrl(const DecodedId& d, Lookup what);

// ---- manufacturer support ------------------------------------------------------
struct SupportTarget {
    std::wstring vendorDisplay;   // e.g. "Dell", "Lenovo", "ASRock"
    std::wstring directUrl;       // empty if no direct link is known
    bool copySerial = false;      // serial must be pasted on the page
    std::wstring searchUrl;       // web search for drivers of the model
    std::wstring boardSearchUrl;  // web search for drivers of the mainboard
};
SupportTarget GetSupportTarget(const SystemInfo& si);

// ---- Windows Update driver search ---------------------------------------------
struct WuDriver {
    std::wstring title, hardwareId, model, provider, driverClass, date;
};
HRESULT SearchWindowsUpdateDrivers(std::vector<WuDriver>& out);

// ---- ID database download ------------------------------------------------------
// Returns a status text for each file; reload g_db afterwards.
void DownloadIdDatabases(std::wstring& pciResult, std::wstring& usbResult);
