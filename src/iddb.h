// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - offline ID databases (pci.ids, usb.ids, ACPI/PNP tables)
// Copyright (c) 2026 Markus Debus
#pragma once
#include "common.h"

struct IdDbInfo {
    std::wstring source;    // file path or "embedded"
    std::wstring version;   // e.g. 2026.12.17
    size_t vendors = 0;
    size_t devices = 0;
};

class IdDatabase {
public:
    void Load();

    // PCI (also used for HD Audio vendor IDs and ACPI IDs with a PCI vendor prefix)
    std::wstring PciVendor(uint32_t ven) const;
    std::wstring PciDevice(uint32_t ven, uint32_t dev) const;
    std::wstring PciSubsystem(uint32_t ven, uint32_t dev, uint32_t subVen, uint32_t subDev) const;
    std::wstring PciClass(int cls, int sub = -1, int progIf = -1) const;

    // USB (also used for HID and Bluetooth devices that carry a USB vendor ID)
    std::wstring UsbVendor(uint32_t vid) const;
    std::wstring UsbDevice(uint32_t vid, uint32_t pid) const;
    std::wstring UsbClass(int cls, int sub = -1, int proto = -1) const;

    // ACPI / PNP
    std::wstring AcpiDevice(const std::wstring& id) const;   // exact ID or prefix pattern ("INT34*")
    std::wstring PnpVendor(const std::wstring& prefix) const; // 3 letter PNP or 4 letter ACPI vendor

    IdDbInfo pciInfo, usbInfo, acpiInfo;

    // Locations that are checked for updated databases (newest wins)
    static std::wstring PreferredSaveDir();
    static std::wstring PeekVersion(const std::string& data);

private:
    struct ClassTable {
        std::unordered_map<uint32_t, std::wstring> cls, sub, prog;
    };
    void ParseIds(const std::string& data, bool usb);
    bool LoadBest(const wchar_t* fileName, const wchar_t* resName, std::string& data, IdDbInfo& info);
    void LoadAcpi();

    std::unordered_map<uint32_t, std::wstring> m_pciVen, m_usbVen;
    std::unordered_map<uint32_t, std::wstring> m_pciDev, m_usbDev;
    std::unordered_map<uint64_t, std::wstring> m_pciSub;
    ClassTable m_pciClass, m_usbClass;
    std::map<std::wstring, std::wstring> m_acpiExact;
    std::vector<std::pair<std::wstring, std::wstring>> m_acpiPrefix;   // longest prefix first
    std::map<std::wstring, std::wstring> m_pnpVendor;
};

extern IdDatabase g_db;
