// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - hardware ID decoder
// Copyright (c) 2026 Markus Debus
#pragma once
#include "common.h"

struct IdField {
    std::wstring token;   // part of the ID, e.g. "VEN_8086"
    std::wstring label;   // e.g. "Vendor"
    std::wstring value;   // e.g. "8086 = Intel Corporation"
};

enum class IdKind { None, Pci, Usb, Acpi, HdAudio, Monitor, Bluetooth, Storage, Software, Virtual, Firmware, Other };

struct DecodedId {
    std::wstring input;        // as entered (trimmed)
    std::wstring normalized;   // enumerator\ID without the instance part
    std::wstring enumerator;   // PCI, USB, HID, ACPI, ...
    std::wstring busDesc;
    IdKind kind = IdKind::None;

    // numeric IDs (PCI namespace for Pci/HdAudio, USB namespace for Usb)
    bool hasVen = false, hasDev = false, hasSub = false, hasClass = false;
    uint32_t ven = 0, dev = 0, subVen = 0, subDev = 0;
    int cls = -1, subCls = -1, progIf = -1;
    bool usbNamespace = false;     // vendor/device are USB IDs

    std::wstring acpiId;           // INT33A1, PNP0C0A, ...
    std::wstring vendorName, deviceName, subsysName, subVendorName, className;
    std::vector<IdField> fields;
    std::vector<std::wstring> hints;

    std::wstring BestName() const;      // "Intel Corporation - Wi-Fi 6 AX201"
    std::wstring ShortQuery() const;    // VEN_8086&DEV_A0F0, VID_046D&PID_C52B, ACPI\INT33A1 ...
    std::wstring FullQuery() const;     // most specific ID (without instance)
    bool HasOnlineIds() const { return hasVen && hasDev && (kind == IdKind::Pci || kind == IdKind::Usb); }
};

DecodedId DecodeId(const std::wstring& id);

// Multi-line explanation (for the detail pane / lookup window / text report)
std::wstring DecodedToText(const DecodedId& d, const std::wstring& indent = L"");

// Decode a free text with one or more IDs (lookup window, /decode)
std::wstring DecodeText(const std::wstring& text);
