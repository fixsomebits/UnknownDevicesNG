// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - offline ID databases (pci.ids, usb.ids, ACPI/PNP tables)
// Copyright (c) 2026 Markus Debus
#include "iddb.h"
#include <algorithm>

IdDatabase g_db;

namespace {

// ---------------------------------------------------------------------------
// Built-in ACPI / PNP device IDs. Only well-known, stable IDs are listed here;
// further entries can be added in an "acpi.ids" file next to the program
// (format: "<ID>  <description>", an ID ending in '*' is a prefix pattern).
// ---------------------------------------------------------------------------
struct KV { const wchar_t* k; const wchar_t* v; };

const KV kAcpiDevices[] = {
    // Standard PNP / ACPI devices defined by Microsoft and the ACPI specification
    { L"PNP0000", L"Programmable interrupt controller (8259)" },
    { L"PNP0100", L"System timer" },
    { L"PNP0103", L"High Precision Event Timer (HPET)" },
    { L"PNP0200", L"DMA controller" },
    { L"PNP0303", L"PS/2 keyboard" },
    { L"PNP0400", L"Parallel port (LPT)" },
    { L"PNP0401", L"Parallel port (ECP)" },
    { L"PNP0500", L"Serial port (COM)" },
    { L"PNP0501", L"Serial port (16550A compatible)" },
    { L"PNP0700", L"Floppy disk controller" },
    { L"PNP0800", L"System speaker" },
    { L"PNP0A03", L"PCI bus" },
    { L"PNP0A05", L"Generic container device" },
    { L"PNP0A06", L"Generic container device (extended I/O bus)" },
    { L"PNP0A08", L"PCI Express root complex" },
    { L"PNP0B00", L"Real-time clock (CMOS)" },
    { L"PNP0C01", L"System board" },
    { L"PNP0C02", L"Motherboard resources" },
    { L"PNP0C04", L"Numeric data processor" },
    { L"PNP0C08", L"ACPI system" },
    { L"PNP0C09", L"Embedded controller (EC)" },
    { L"PNP0C0A", L"Control method battery" },
    { L"PNP0C0B", L"Fan" },
    { L"PNP0C0C", L"Power button" },
    { L"PNP0C0D", L"Lid switch" },
    { L"PNP0C0E", L"Sleep button" },
    { L"PNP0C0F", L"PCI interrupt link" },
    { L"PNP0C14", L"ACPI WMI interface (vendor hotkeys, BIOS settings)" },
    { L"PNP0C15", L"Docking station" },
    { L"PNP0C33", L"Hardware error device (WHEA)" },
    { L"PNP0C40", L"Windows button array" },
    { L"PNP0C50", L"HID over I2C device (touchpad, touchscreen, sensor)" },
    { L"PNP0C60", L"Laptop/slate mode indicator (convertible)" },
    { L"PNP0C70", L"Dock mode indicator" },
    { L"PNP0C80", L"Memory device" },
    { L"PNP0D10", L"USB xHCI controller (ACPI enumerated)" },
    { L"PNP0D40", L"SD host controller" },
    { L"PNP0D80", L"System power management controller (Modern Standby)" },
    { L"PNP0F13", L"PS/2 mouse / touchpad" },
    { L"ACPI0003", L"AC adapter" },
    { L"ACPI0004", L"ACPI module device" },
    { L"ACPI0006", L"GPE block device" },
    { L"ACPI0007", L"Processor" },
    { L"ACPI0008", L"Ambient light sensor" },
    { L"ACPI000A", L"I/O APIC" },
    { L"ACPI000C", L"Processor aggregator" },
    { L"ACPI000D", L"Power meter" },
    { L"ACPI000E", L"Time and alarm device" },
    { L"ACPI0010", L"Processor container" },
    { L"ACPI0011", L"Generic buttons device" },
    { L"ACPI0012", L"NVDIMM root device" },
    { L"ACPI0013", L"Generic event device" },
    { L"MSFT0101", L"Trusted Platform Module 2.0 (TPM)" },
    // Intel
    { L"INT0800",  L"Intel firmware hub" },
    { L"INT33A0",  L"Intel Smart Connect Technology" },
    { L"INT33A1",  L"Intel Power Engine Plug-in" },
    { L"INT33D5",  L"Intel HID Event Filter (hotkeys, buttons)" },
    { L"INT3400",  L"Intel Dynamic Platform and Thermal Framework (DPTF) manager" },
    { L"INT3402",  L"Intel DPTF memory participant" },
    { L"INT3403",  L"Intel DPTF generic participant (temperature sensor)" },
    { L"INT3407",  L"Intel DPTF power participant" },
    { L"INT344B",  L"Intel Serial IO GPIO controller (Sunrise Point-LP)" },
    { L"INT345D",  L"Intel Serial IO GPIO controller (Sunrise Point-H)" },
    { L"INT3450",  L"Intel Serial IO GPIO controller (Cannon Lake)" },
    { L"INT3472",  L"Intel camera power control logic (INT3472)" },
    { L"INT34BB",  L"Intel Serial IO GPIO controller (Comet Lake)" },
    { L"INT34C5",  L"Intel Serial IO GPIO controller (Tiger Lake)" },
    // AMD
    { L"AMDI0010", L"AMD I2C controller" },
    { L"AMDI0020", L"AMD UART controller" },
    { L"AMDI0030", L"AMD GPIO controller" },
    // OEM specific
    { L"ATK0100",  L"ASUS ATK ACPI device (hotkeys, ATKACPI driver)" },
    { L"HPQ6001",  L"HP wireless button" },
    { L"HPQ6007",  L"HP mobile data protection sensor (accelerometer)" },
    { L"VPC2004",  L"Lenovo ACPI virtual power controller (energy management)" },
};

// Prefix patterns: description used when no exact entry exists
const KV kAcpiPrefixes[] = {
    { L"INTC1",   L"Intel platform device (chipset, Serial IO, Dynamic Tuning, sensors)" },
    { L"INT33",   L"Intel platform device (chipset, Serial IO, Dynamic Tuning, sensors)" },
    { L"INT34",   L"Intel platform device (chipset, Serial IO, Dynamic Tuning, sensors)" },
    { L"INT3F",   L"Intel platform device (chipset, Serial IO, Dynamic Tuning, sensors)" },
    { L"AMDI",    L"AMD platform device (chipset, GPIO, I2C, power management)" },
    { L"ELAN",    L"ELAN touchpad / touchscreen" },
    { L"ETD",     L"ELAN touchpad" },
    { L"SYNA",    L"Synaptics touchpad / touch controller" },
    { L"SYN",     L"Synaptics touchpad" },
    { L"ALPS",    L"Alps touchpad" },
    { L"WCOM",    L"Wacom pen / touch digitizer" },
    { L"ATML",    L"Atmel / Microchip touch controller" },
    { L"GDIX",    L"Goodix touch controller / fingerprint reader" },
    { L"MSHW",    L"Microsoft Surface hardware component" },
    { L"OVTI",    L"OmniVision camera sensor" },
    { L"ESSX",    L"Everest Semiconductor audio codec" },
    { L"10EC",    L"Realtek component (audio codec, card reader, ...)" },
    { L"HPQ",     L"HP specific system device" },
    { L"LEN",     L"Lenovo specific system device" },
    { L"IDEA",    L"Lenovo IdeaPad specific system device" },
    { L"DELL",    L"Dell specific system device" },
    { L"DLL",     L"Dell component (often touchpad)" },
    { L"ATK",     L"ASUS specific system device" },
    { L"TOS",     L"Toshiba / Dynabook specific system device" },
    { L"FUJ",     L"Fujitsu specific system device" },
    { L"SNY",     L"Sony specific system device" },
    { L"NTC",     L"Nuvoton device (often TPM)" },
    { L"IFX",     L"Infineon device (often TPM)" },
    { L"BCM",     L"Broadcom device (Bluetooth / WLAN / GPS)" },
    { L"QCOM",    L"Qualcomm device" },
    { L"NVDA",    L"NVIDIA device" },
    { L"PNP",     L"Standard PNP device defined by Microsoft" },
    { L"ACPI",    L"Standard device defined by the ACPI specification" },
    { L"MSFT",    L"Device defined by Microsoft" },
};

// PNP / ACPI vendor prefixes (3 letters: EISA/PNP IDs, also used by monitors; 4 letters: ACPI IDs)
const KV kPnpVendors[] = {
    { L"ACI", L"ASUSTeK Computer" }, { L"ACR", L"Acer" }, { L"AMD", L"Advanced Micro Devices (AMD)" },
    { L"AMDI", L"Advanced Micro Devices (AMD)" }, { L"AOC", L"AOC" }, { L"APP", L"Apple" },
    { L"ATK", L"ASUSTeK Computer" }, { L"ATML", L"Atmel / Microchip" }, { L"AUO", L"AU Optronics" },
    { L"AUS", L"ASUSTeK Computer" }, { L"BCM", L"Broadcom" }, { L"BNQ", L"BenQ" }, { L"BOE", L"BOE Technology" },
    { L"CMN", L"Chimei Innolux" }, { L"CMO", L"Chi Mei Optoelectronics" }, { L"DEL", L"Dell" },
    { L"DELL", L"Dell" }, { L"DLL", L"Dell" }, { L"EIZ", L"EIZO" }, { L"ELAN", L"ELAN Microelectronics" },
    { L"ENC", L"EIZO" }, { L"ESSX", L"Everest Semiconductor" }, { L"ETD", L"ELAN Microelectronics" },
    { L"FUJ", L"Fujitsu" }, { L"FUS", L"Fujitsu Siemens" }, { L"GBT", L"Gigabyte" }, { L"GDIX", L"Goodix" },
    { L"GSM", L"LG Electronics" }, { L"HPN", L"HP" }, { L"HPQ", L"HP" }, { L"HSD", L"HannStar Display" },
    { L"HWP", L"HP" }, { L"IDEA", L"Lenovo" }, { L"IFX", L"Infineon" }, { L"INT", L"Intel" },
    { L"INTC", L"Intel" }, { L"IVM", L"iiyama" }, { L"IVO", L"InfoVision Optoelectronics" },
    { L"LEN", L"Lenovo" }, { L"LGD", L"LG Display" }, { L"MEI", L"Panasonic" }, { L"MSFT", L"Microsoft" },
    { L"MSHW", L"Microsoft (Surface)" }, { L"MSI", L"Micro-Star International (MSI)" }, { L"NEC", L"NEC" },
    { L"NTC", L"Nuvoton" }, { L"NVDA", L"NVIDIA" }, { L"OVTI", L"OmniVision" }, { L"PHL", L"Philips" },
    { L"PNP", L"Microsoft (standard PNP device)" }, { L"QCOM", L"Qualcomm" }, { L"RHT", L"Red Hat (virtual)" },
    { L"SAM", L"Samsung" }, { L"SDC", L"Samsung Display" }, { L"SHP", L"Sharp" }, { L"SNY", L"Sony" },
    { L"SYN", L"Synaptics" }, { L"SYNA", L"Synaptics" }, { L"TOS", L"Toshiba / Dynabook" }, { L"TSB", L"Toshiba" },
    { L"VMW", L"VMware (virtual)" }, { L"VSC", L"ViewSonic" }, { L"WCOM", L"Wacom" },
};

inline uint64_t SubKey(uint32_t v, uint32_t d, uint32_t sv, uint32_t sd)
{
    return ((uint64_t)v << 48) | ((uint64_t)d << 32) | ((uint64_t)sv << 16) | sd;
}

bool Hex4At(const char* p, size_t len, uint32_t& out)
{
    if (len < 4) return false;
    uint32_t v = 0;
    for (int i = 0; i < 4; ++i) {
        char c = p[i];
        v <<= 4;
        if (c >= '0' && c <= '9') v |= (uint32_t)(c - '0');
        else if (c >= 'a' && c <= 'f') v |= (uint32_t)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') v |= (uint32_t)(c - 'A' + 10);
        else return false;
    }
    out = v;
    return true;
}

bool Hex2At(const char* p, size_t len, uint32_t& out)
{
    if (len < 2) return false;
    uint32_t v = 0;
    for (int i = 0; i < 2; ++i) {
        char c = p[i];
        v <<= 4;
        if (c >= '0' && c <= '9') v |= (uint32_t)(c - '0');
        else if (c >= 'a' && c <= 'f') v |= (uint32_t)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') v |= (uint32_t)(c - 'A' + 10);
        else return false;
    }
    out = v;
    return true;
}

std::wstring NameAfter(const char* p, size_t len, size_t skip)
{
    if (len <= skip) return L"";
    size_t i = skip;
    while (i < len && (p[i] == ' ' || p[i] == '\t')) ++i;
    size_t e = len;
    while (e > i && (p[e - 1] == '\r' || p[e - 1] == ' ' || p[e - 1] == '\t')) --e;
    return util::Utf8ToWide(p + i, e - i);
}

bool LoadResource(const wchar_t* name, std::string& out)
{
    HRSRC r = FindResourceW(nullptr, name, MAKEINTRESOURCEW(10) /* RT_RCDATA */);
    if (!r) return false;
    HGLOBAL g = ::LoadResource(nullptr, r);
    if (!g) return false;
    DWORD sz = SizeofResource(nullptr, r);
    const char* p = (const char*)LockResource(g);
    if (!p || !sz) return false;
    out.assign(p, sz);
    return true;
}

} // namespace

std::wstring IdDatabase::PeekVersion(const std::string& data)
{
    size_t lim = std::min<size_t>(data.size(), 4096);
    size_t p = data.find("Version:");
    if (p == std::string::npos || p > lim) return L"";
    p += 8;
    while (p < data.size() && (data[p] == ' ' || data[p] == '\t')) ++p;
    size_t e = p;
    while (e < data.size() && data[e] != '\r' && data[e] != '\n' && data[e] != ' ') ++e;
    return util::Utf8ToWide(data.substr(p, e - p));
}

std::wstring IdDatabase::PreferredSaveDir()
{
    std::wstring exeDir = util::ExeDir();
    if (util::IsDirWritable(exeDir)) return exeDir;
    return util::LocalDataDir();
}

bool IdDatabase::LoadBest(const wchar_t* fileName, const wchar_t* resName, std::string& data, IdDbInfo& info)
{
    struct Cand { std::wstring src; std::string data; std::wstring ver; };
    std::vector<Cand> c;
    std::wstring paths[2] = { util::ExeDir() + L"\\" + fileName, util::LocalDataDir() + L"\\" + fileName };
    for (auto& p : paths) {
        Cand x;
        if (util::FileExists(p) && util::ReadFileBytes(p, x.data) && x.data.size() > 1000) {
            x.src = p;
            x.ver = PeekVersion(x.data);
            c.push_back(std::move(x));
        }
    }
    {
        Cand x;
        if (LoadResource(resName, x.data)) {
            x.src = L"embedded";
            x.ver = PeekVersion(x.data);
            c.push_back(std::move(x));
        }
    }
    if (c.empty()) return false;
    // newest version wins (versions are YYYY.MM.DD and compare lexicographically)
    size_t best = 0;
    for (size_t i = 1; i < c.size(); ++i)
        if (c[i].ver > c[best].ver) best = i;
    data = std::move(c[best].data);
    info.source = c[best].src;
    info.version = c[best].ver;
    return true;
}

void IdDatabase::ParseIds(const std::string& data, bool usb)
{
    auto& venMap = usb ? m_usbVen : m_pciVen;
    auto& devMap = usb ? m_usbDev : m_pciDev;
    ClassTable& ct = usb ? m_usbClass : m_pciClass;

    enum Mode { Vendors, Classes, Other } mode = Vendors;
    uint32_t curVen = 0, curDev = 0, curCls = 0, curSub = 0;
    bool haveVen = false, haveDev = false, haveCls = false, haveSub = false;

    const char* p = data.data();
    const char* end = p + data.size();
    while (p < end) {
        const char* nl = (const char*)memchr(p, '\n', (size_t)(end - p));
        const char* le = nl ? nl : end;
        size_t len = (size_t)(le - p);
        const char* line = p;
        p = nl ? nl + 1 : end;
        if (len == 0 || line[0] == '#' || line[0] == '\r') continue;

        int tabs = 0;
        while ((size_t)tabs < len && line[tabs] == '\t') ++tabs;
        const char* s = line + tabs;
        size_t sl = len - (size_t)tabs;

        if (tabs == 0) {
            uint32_t v;
            if (Hex4At(s, sl, v) && sl > 4 && (s[4] == ' ' || s[4] == '\t')) {
                mode = Vendors;
                curVen = v; haveVen = true; haveDev = false;
                venMap[v] = NameAfter(s, sl, 4);
            } else if (sl > 2 && s[0] == 'C' && s[1] == ' ') {
                mode = Classes;
                uint32_t c;
                if (Hex2At(s + 2, sl - 2, c)) {
                    curCls = c; haveCls = true; haveSub = false;
                    ct.cls[c] = NameAfter(s, sl, 4);
                }
            } else {
                mode = Other;   // AT, HID, R, BIAS, PHY, HUT, L, HCC, VT ... sections of usb.ids
            }
            continue;
        }

        if (mode == Vendors && haveVen) {
            uint32_t v;
            if (tabs == 1 && Hex4At(s, sl, v)) {
                curDev = v; haveDev = true;
                devMap[(curVen << 16) | v] = NameAfter(s, sl, 4);
            } else if (tabs == 2 && haveDev && !usb && sl > 9) {
                uint32_t sv, sd;
                if (Hex4At(s, sl, sv) && Hex4At(s + 5, sl - 5, sd))
                    m_pciSub[SubKey(curVen, curDev, sv, sd)] = NameAfter(s, sl, 9);
            }
        } else if (mode == Classes && haveCls) {
            uint32_t v;
            if (tabs == 1 && Hex2At(s, sl, v)) {
                curSub = v; haveSub = true;
                ct.sub[(curCls << 8) | v] = NameAfter(s, sl, 2);
            } else if (tabs == 2 && haveSub && Hex2At(s, sl, v)) {
                ct.prog[(curCls << 16) | (curSub << 8) | v] = NameAfter(s, sl, 2);
            }
        }
    }
}

void IdDatabase::LoadAcpi()
{
    m_acpiExact.clear();
    m_acpiPrefix.clear();
    m_pnpVendor.clear();
    for (const auto& e : kAcpiDevices) m_acpiExact[e.k] = e.v;
    for (const auto& e : kAcpiPrefixes) m_acpiPrefix.emplace_back(e.k, e.v);
    for (const auto& e : kPnpVendors) m_pnpVendor[e.k] = e.v;
    acpiInfo.source = L"built-in";

    // Optional user extension: acpi.ids next to the program or in %LOCALAPPDATA%
    std::wstring paths[2] = { util::ExeDir() + L"\\acpi.ids", util::LocalDataDir() + L"\\acpi.ids" };
    for (auto& path : paths) {
        std::string raw;
        if (!util::FileExists(path) || !util::ReadFileBytes(path, raw)) continue;
        acpiInfo.source += L" + " + path;
        for (auto& line : util::Split(util::Utf8ToWide(raw), L'\n')) {
            std::wstring l = util::Trim(line);
            if (l.empty() || l[0] == L'#' || l[0] == L';') continue;
            size_t sp = l.find_first_of(L" \t");
            if (sp == std::wstring::npos) continue;
            std::wstring id = util::Upper(l.substr(0, sp));
            std::wstring desc = util::Trim(l.substr(sp));
            if (id.size() > 1 && id.back() == L'*') {
                id.pop_back();
                m_acpiPrefix.insert(m_acpiPrefix.begin(), { id, desc });
            } else if (id.rfind(L"VENDOR:", 0) == 0) {
                m_pnpVendor[id.substr(7)] = desc;
            } else {
                m_acpiExact[id] = desc;
            }
        }
    }
    std::stable_sort(m_acpiPrefix.begin(), m_acpiPrefix.end(),
                     [](const auto& a, const auto& b) { return a.first.size() > b.first.size(); });
    acpiInfo.devices = m_acpiExact.size();
    acpiInfo.vendors = m_pnpVendor.size();
}

void IdDatabase::Load()
{
    m_pciVen.clear(); m_pciDev.clear(); m_pciSub.clear();
    m_usbVen.clear(); m_usbDev.clear();
    m_pciClass = ClassTable(); m_usbClass = ClassTable();
    pciInfo = IdDbInfo(); usbInfo = IdDbInfo();

    std::string data;
    if (LoadBest(L"pci.ids", L"PCI_IDS", data, pciInfo)) {
        ParseIds(data, false);
        pciInfo.vendors = m_pciVen.size();
        pciInfo.devices = m_pciDev.size();
    }
    data.clear();
    if (LoadBest(L"usb.ids", L"USB_IDS", data, usbInfo)) {
        ParseIds(data, true);
        usbInfo.vendors = m_usbVen.size();
        usbInfo.devices = m_usbDev.size();
    }
    LoadAcpi();
}

std::wstring IdDatabase::PciVendor(uint32_t ven) const
{
    auto it = m_pciVen.find(ven);
    return it == m_pciVen.end() ? L"" : it->second;
}

std::wstring IdDatabase::PciDevice(uint32_t ven, uint32_t dev) const
{
    auto it = m_pciDev.find((ven << 16) | dev);
    return it == m_pciDev.end() ? L"" : it->second;
}

std::wstring IdDatabase::PciSubsystem(uint32_t ven, uint32_t dev, uint32_t subVen, uint32_t subDev) const
{
    auto it = m_pciSub.find(SubKey(ven, dev, subVen, subDev));
    return it == m_pciSub.end() ? L"" : it->second;
}

static std::wstring ClassName(const std::unordered_map<uint32_t, std::wstring>& clsMap,
                              const std::unordered_map<uint32_t, std::wstring>& subMap,
                              const std::unordered_map<uint32_t, std::wstring>& progMap,
                              int cls, int sub, int prog)
{
    std::wstring r;
    if (cls < 0) return r;
    auto c = clsMap.find((uint32_t)cls);
    if (c == clsMap.end()) return r;
    r = c->second;
    if (sub >= 0) {
        auto s = subMap.find(((uint32_t)cls << 8) | (uint32_t)sub);
        if (s != subMap.end()) {
            r += L" / " + s->second;
            if (prog >= 0) {
                auto pi = progMap.find(((uint32_t)cls << 16) | ((uint32_t)sub << 8) | (uint32_t)prog);
                if (pi != progMap.end()) r += L" / " + pi->second;
            }
        }
    }
    return r;
}

std::wstring IdDatabase::PciClass(int cls, int sub, int progIf) const
{
    return ClassName(m_pciClass.cls, m_pciClass.sub, m_pciClass.prog, cls, sub, progIf);
}

std::wstring IdDatabase::UsbVendor(uint32_t vid) const
{
    auto it = m_usbVen.find(vid);
    return it == m_usbVen.end() ? L"" : it->second;
}

std::wstring IdDatabase::UsbDevice(uint32_t vid, uint32_t pid) const
{
    auto it = m_usbDev.find((vid << 16) | pid);
    return it == m_usbDev.end() ? L"" : it->second;
}

std::wstring IdDatabase::UsbClass(int cls, int sub, int proto) const
{
    return ClassName(m_usbClass.cls, m_usbClass.sub, m_usbClass.prog, cls, sub, proto);
}

std::wstring IdDatabase::AcpiDevice(const std::wstring& id) const
{
    std::wstring u = util::Upper(id);
    auto it = m_acpiExact.find(u);
    if (it != m_acpiExact.end()) return it->second;
    for (const auto& p : m_acpiPrefix)
        if (u.compare(0, p.first.size(), p.first) == 0) return p.second;
    return L"";
}

std::wstring IdDatabase::PnpVendor(const std::wstring& prefix) const
{
    auto it = m_pnpVendor.find(util::Upper(prefix));
    return it == m_pnpVendor.end() ? L"" : it->second;
}
