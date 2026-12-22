// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - hardware ID decoder
// Copyright (c) 2026 Markus Debus
#include "hwid.h"
#include "iddb.h"
#include "lang.h"
#include <cwctype>

using util::Hex;
using util::Upper;

namespace {

struct Tok { std::wstring raw, key, val; };

std::vector<Tok> Tokenize(const std::wstring& rest)
{
    std::vector<Tok> r;
    for (auto& part : util::Split(rest, L'&')) {
        if (part.empty()) continue;
        Tok t;
        t.raw = part;
        size_t us = part.find(L'_');
        if (us == std::wstring::npos) { t.key = Upper(part); }
        else { t.key = Upper(part.substr(0, us)); t.val = part.substr(us + 1); }
        r.push_back(t);
    }
    return r;
}

bool Hex4(const std::wstring& s, uint32_t& v) { return s.size() == 4 && util::ParseHex(s, v); }

std::wstring Named(uint32_t v, int digits, const std::wstring& name)
{
    return Hex(v, digits) + L" = " + (name.empty() ? std::wstring(T(S::D_Unknown)) : name);
}

void Field(DecodedId& d, const std::wstring& token, S label, const std::wstring& value)
{
    d.fields.push_back({ token, T(label), value });
}

std::wstring ShortVendor(const std::wstring& v)
{
    size_t a = v.find(L'['), b = v.find(L']');
    if (a != std::wstring::npos && b != std::wstring::npos && b > a + 1) return v.substr(a + 1, b - a - 1);
    static const wchar_t* suffixes[] = { L" Semiconductor Co., Ltd.", L" Technology Co., Ltd", L" Co., Ltd.", L" Co., Ltd",
                                         L" Co.,Ltd.", L", Ltd.", L" Ltd.",
                                         L" Limited", L" Corporation", L" Corp.", L", Inc.", L" Inc.", L" GmbH", L" AG" };
    std::wstring r = v;
    for (auto s : suffixes)
        if (util::EndsWithI(r, s)) { r.resize(r.size() - wcslen(s)); break; }
    return r;
}

std::wstring GpuVendor(uint32_t ven, const std::wstring& name)
{
    switch (ven) {
    case 0x8086: return L"Intel";
    case 0x1002: case 0x1022: return L"AMD";
    case 0x10DE: return L"NVIDIA";
    default: return name.empty() ? L"?" : ShortVendor(name);
    }
}

// ---------------------------------------------------------------- PCI ------
void DecodePci(DecodedId& d, const std::vector<Tok>& toks)
{
    std::wstring rev;
    std::vector<Tok> other;
    std::wstring ccRaw;
    for (auto& t : toks) {
        uint32_t v;
        if (t.key == L"VEN" && Hex4(t.val, v)) { d.ven = v; d.hasVen = true; }
        else if (t.key == L"DEV" && Hex4(t.val, v)) { d.dev = v; d.hasDev = true; }
        else if (t.key == L"SUBSYS" && t.val.size() == 8 && util::IsHex(t.val)) {
            util::ParseHex(t.val.substr(0, 4), d.subDev);
            util::ParseHex(t.val.substr(4, 4), d.subVen);
            d.hasSub = true;
        }
        else if (t.key == L"REV") rev = t.val;
        else if (t.key == L"CC" && util::IsHex(t.val) && t.val.size() >= 2 && t.val.size() <= 6) {
            ccRaw = t.val;
            uint32_t x;
            util::ParseHex(t.val.substr(0, 2), x); d.cls = (int)x;
            if (t.val.size() >= 4) { util::ParseHex(t.val.substr(2, 2), x); d.subCls = (int)x; }
            if (t.val.size() >= 6) { util::ParseHex(t.val.substr(4, 2), x); d.progIf = (int)x; }
            d.hasClass = true;
        }
        else other.push_back(t);
    }
    if (d.hasVen) {
        d.vendorName = g_db.PciVendor(d.ven);
        Field(d, L"VEN_" + Hex(d.ven, 4), S::D_Vendor, Named(d.ven, 4, d.vendorName));
    }
    if (d.hasVen && d.hasDev) {
        d.deviceName = g_db.PciDevice(d.ven, d.dev);
        Field(d, L"DEV_" + Hex(d.dev, 4), S::D_Device, Named(d.dev, 4, d.deviceName));
    }
    if (d.hasSub) {
        d.subVendorName = g_db.PciVendor(d.subVen);
        if (d.hasVen && d.hasDev) d.subsysName = g_db.PciSubsystem(d.ven, d.dev, d.subVen, d.subDev);
        std::wstring tok = L"SUBSYS_" + Hex(d.subDev, 4) + Hex(d.subVen, 4);
        Field(d, tok, S::D_SubVendor, Named(d.subVen, 4, d.subVendorName));
        Field(d, L"", S::D_Subsystem, Named(d.subDev, 4, d.subsysName));
    }
    if (!rev.empty()) Field(d, L"REV_" + rev, S::D_Revision, rev);
    if (d.hasClass) {
        d.className = g_db.PciClass(d.cls, d.subCls, d.progIf);
        Field(d, L"CC_" + ccRaw, S::D_Class, Upper(ccRaw) + L" = " + (d.className.empty() ? std::wstring(T(S::D_Unknown)) : d.className));
    }
    for (auto& t : other) Field(d, t.raw, S::D_Type, L"");

    if (d.hasSub && d.subVen != 0 && d.subVen != 0xFFFF && d.subVen != d.ven && !d.subVendorName.empty())
        d.hints.push_back(TF(S::H_PciOem, ShortVendor(d.subVendorName).c_str()));
    if (d.cls == 0x03)
        d.hints.push_back(TF(S::H_Gpu, GpuVendor(d.ven, d.vendorName).c_str()));
    else if (d.cls == 0x0C && d.subCls == 0x05)
        d.hints.push_back(T(S::H_SmBus));
    else if (d.ven == 0x8086 && d.cls == 0x07 && d.subCls == 0x80)
        d.hints.push_back(T(S::H_Mei));
}

// ---------------------------------------------------------------- USB / HID -
std::wstring HidUsage(uint32_t page, uint32_t usage)
{
    struct U { uint32_t p, u; const wchar_t* n; };
    static const U table[] = {
        { 0x01, 0x01, L"Generic Desktop / Pointer" }, { 0x01, 0x02, L"Generic Desktop / Mouse" },
        { 0x01, 0x04, L"Generic Desktop / Joystick" }, { 0x01, 0x05, L"Generic Desktop / Gamepad" },
        { 0x01, 0x06, L"Generic Desktop / Keyboard" }, { 0x01, 0x07, L"Generic Desktop / Keypad" },
        { 0x01, 0x80, L"Generic Desktop / System Control (power, sleep)" },
        { 0x0C, 0x01, L"Consumer Control (media keys)" },
        { 0x0D, 0x01, L"Digitizer" }, { 0x0D, 0x02, L"Digitizer / Pen" },
        { 0x0D, 0x04, L"Digitizer / Touch Screen" }, { 0x0D, 0x05, L"Digitizer / Touch Pad" },
        { 0x0D, 0x0E, L"Digitizer / Device Configuration" },
        { 0x20, 0x01, L"Sensor" },
        { 0x59, 0x01, L"Lighting and Illumination" },
        { 0x84, 0x04, L"Power Device / UPS" },
    };
    for (auto& e : table) if (e.p == page && e.u == usage) return e.n;
    if (page == 0x20) return L"Sensor";
    if (page >= 0xFF00) return L"Vendor-defined";
    return L"";
}

void DecodeUsb(DecodedId& d, const std::vector<Tok>& toks)
{
    d.usbNamespace = true;
    int cls = -1, sub = -1, prot = -1;
    for (auto& t : toks) {
        uint32_t v;
        std::wstring up = Upper(t.raw);
        if (t.key == L"VID" && Hex4(t.val, v)) { d.ven = v; d.hasVen = true; }
        else if (t.key == L"PID" && Hex4(t.val, v)) { d.dev = v; d.hasDev = true; }
        else if (t.key == L"REV" && t.val.size() == 4) {
            Field(d, t.raw, S::D_Revision, TF(S::D_UsbBcd, (t.val.substr(0, 2) + L"." + t.val.substr(2)).c_str()));
        }
        else if (t.key == L"MI") Field(d, t.raw, S::D_Interface, TF(S::D_Interface0, t.val.c_str()));
        else if (t.key.rfind(L"COL", 0) == 0) Field(d, t.raw, S::D_Collection, t.raw.substr(3));
        else if (t.key == L"CLASS" && util::ParseHex(t.val, v)) cls = (int)v;
        else if (t.key == L"SUBCLASS" && util::ParseHex(t.val, v)) sub = (int)v;
        else if (t.key == L"PROT" && util::ParseHex(t.val, v)) prot = (int)v;
        else if (up.rfind(L"UP:", 0) == 0) {
            // HID usage page / usage: UP:0001_U:0006
            uint32_t page = 0, usage = 0;
            size_t u = up.find(L"_U:");
            util::ParseHex(up.substr(3, u == std::wstring::npos ? std::wstring::npos : u - 3), page);
            if (u != std::wstring::npos) util::ParseHex(up.substr(u + 3), usage);
            std::wstring n = HidUsage(page, usage);
            Field(d, t.raw, S::D_Usage, Hex(page, 4) + L":" + Hex(usage, 4) + (n.empty() ? L"" : L" = " + n));
        }
        else Field(d, t.raw, S::D_Type, L"");
    }
    if (d.hasVen) {
        d.vendorName = g_db.UsbVendor(d.ven);
        d.fields.insert(d.fields.begin(), { L"VID_" + Hex(d.ven, 4), T(S::D_Vendor), Named(d.ven, 4, d.vendorName) });
    }
    if (d.hasVen && d.hasDev) {
        d.deviceName = g_db.UsbDevice(d.ven, d.dev);
        d.fields.insert(d.fields.begin() + 1, { L"PID_" + Hex(d.dev, 4), T(S::D_Product), Named(d.dev, 4, d.deviceName) });
    }
    if (cls >= 0) {
        d.cls = cls; d.subCls = sub; d.progIf = prot; d.hasClass = true;
        d.className = g_db.UsbClass(cls, sub, prot);
        Field(d, L"Class_" + Hex((uint32_t)cls, 2), S::D_Class,
              Hex((uint32_t)cls, 2) + (sub >= 0 ? L"/" + Hex((uint32_t)sub, 2) : L"") + (prot >= 0 ? L"/" + Hex((uint32_t)prot, 2) : L"") +
              L" = " + (d.className.empty() ? std::wstring(T(S::D_Unknown)) : d.className));
    }
}

// ---------------------------------------------------------------- Bluetooth -
std::wstring BtService(uint32_t uuid16)
{
    struct B { uint32_t id; const wchar_t* n; };
    static const B table[] = {
        { 0x1101, L"Serial Port (SPP)" }, { 0x1103, L"Dial-up Networking" }, { 0x1105, L"OBEX Object Push" },
        { 0x1106, L"OBEX File Transfer" }, { 0x1108, L"Headset" }, { 0x110A, L"Audio Source (A2DP)" },
        { 0x110B, L"Audio Sink (A2DP)" }, { 0x110C, L"A/V Remote Control Target (AVRCP)" },
        { 0x110E, L"A/V Remote Control (AVRCP)" }, { 0x1112, L"Headset Audio Gateway" },
        { 0x1115, L"PAN User" }, { 0x1116, L"Network Access Point (PAN)" }, { 0x111E, L"Hands-Free" },
        { 0x111F, L"Hands-Free Audio Gateway" }, { 0x1124, L"Human Interface Device (HID)" },
        { 0x112F, L"Phonebook Access" }, { 0x1132, L"Message Access" }, { 0x1200, L"PnP Information" },
        { 0x1800, L"Generic Access (BLE)" }, { 0x1801, L"Generic Attribute (BLE)" },
        { 0x180A, L"Device Information (BLE)" }, { 0x180F, L"Battery Service (BLE)" },
        { 0x1812, L"HID over GATT (BLE)" },
    };
    for (auto& e : table) if (e.id == uuid16) return e.n;
    return L"";
}

std::wstring BtCompany(uint32_t id)
{
    switch (id) {
    case 0x0002: return L"Intel";
    case 0x0006: return L"Microsoft";
    case 0x000A: return L"Qualcomm (CSR)";
    case 0x000F: return L"Broadcom";
    case 0x001D: return L"Qualcomm";
    case 0x004C: return L"Apple";
    case 0x0057: return L"Harman International";
    case 0x0075: return L"Samsung Electronics";
    case 0x0087: return L"Garmin";
    case 0x009E: return L"Bose";
    case 0x00E0: return L"Google";
    default: return L"";
    }
}

void DecodeBluetooth(DecodedId& d, const std::wstring& rest)
{
    std::wstring u = Upper(rest);
    if (!u.empty() && u[0] == L'{') {
        size_t e = u.find(L'}');
        if (e != std::wstring::npos) {
            std::wstring uuid = u.substr(1, e - 1);
            std::wstring name;
            if (uuid.size() == 36 && uuid.compare(0, 4, L"0000") == 0 && uuid.compare(8, 28, L"-0000-1000-8000-00805F9B34FB") == 0) {
                uint32_t s16 = 0;
                util::ParseHex(uuid.substr(4, 4), s16);
                name = BtService(s16);
            }
            Field(d, u.substr(0, e + 1), S::D_Service, name.empty() ? uuid : name);
        }
    }
    size_t p = u.find(L"VID&");
    if (p != std::wstring::npos) {
        size_t s = p + 4, e = s;
        while (e < u.size() && std::iswxdigit(u[e])) ++e;
        std::wstring hex = u.substr(s, e - s);
        uint32_t src = 2, vid = 0;
        if (hex.size() >= 6) {
            util::ParseHex(hex.substr(0, hex.size() - 4), src);
            util::ParseHex(hex.substr(hex.size() - 4), vid);
            if (src == 2) {
                d.usbNamespace = true;
                d.ven = vid; d.hasVen = true;
                d.vendorName = g_db.UsbVendor(vid);
                Field(d, L"VID&" + hex, S::D_Vendor, TF(S::D_UsbVidNs, Named(vid, 4, d.vendorName).c_str()));
            } else {
                d.vendorName = BtCompany(vid);
                Field(d, L"VID&" + hex, S::D_Vendor, TF(S::D_BtSig, Named(vid, 4, d.vendorName).c_str()));
            }
        }
    }
    p = u.find(L"PID&");
    if (p != std::wstring::npos) {
        std::wstring hex = u.substr(p + 4, 4);
        uint32_t pid;
        if (Hex4(hex, pid)) {
            d.dev = pid; d.hasDev = true;
            if (d.usbNamespace && d.hasVen) d.deviceName = g_db.UsbDevice(d.ven, pid);
            Field(d, L"PID&" + hex, S::D_Product, Named(pid, 4, d.deviceName));
        }
    }
    if (d.usbNamespace && d.hasVen && d.hasDev) d.kind = IdKind::Usb;
}

// ---------------------------------------------------------------- HD Audio --
void DecodeHdAudio(DecodedId& d, const std::vector<Tok>& toks)
{
    DecodedId tmp;   // collects FUNC/REV/other fields, appended after vendor/codec
    for (auto& t : toks) {
        uint32_t v;
        if (t.key == L"FUNC") {
            std::wstring what = t.val == L"01" ? L"Audio" : t.val == L"02" ? L"Modem" : L"";
            Field(tmp, t.raw, S::D_Function, t.val + (what.empty() ? L"" : L" = " + what));
        }
        else if (t.key == L"VEN" && Hex4(t.val, v)) { d.ven = v; d.hasVen = true; }
        else if (t.key == L"DEV" && Hex4(t.val, v)) { d.dev = v; d.hasDev = true; }
        else if (t.key == L"SUBSYS" && t.val.size() == 8 && util::IsHex(t.val)) {
            // HD Audio subsystem IDs carry the vendor in the upper 16 bits
            util::ParseHex(t.val.substr(0, 4), d.subVen);
            util::ParseHex(t.val.substr(4, 4), d.subDev);
            d.hasSub = true;
        }
        else if (t.key == L"REV") Field(tmp, t.raw, S::D_Revision, t.val);
        else Field(tmp, t.raw, S::D_Type, L"");
    }
    if (d.hasVen) {
        d.vendorName = g_db.PciVendor(d.ven);
        d.fields.push_back({ L"VEN_" + Hex(d.ven, 4), T(S::D_Vendor), Named(d.ven, 4, d.vendorName) });
    }
    std::wstring codec;
    if (d.hasVen && d.hasDev) {
        std::wstring devHex = Hex(d.dev, 4);
        if (d.ven == 0x10EC) {
            size_t nz = devHex.find_first_not_of(L'0');
            std::wstring num = nz == std::wstring::npos ? devHex : devHex.substr(nz);
            bool digits = true;
            for (wchar_t c : num) if (!std::iswdigit(c)) digits = false;
            if (digits) codec = L"ALC" + num;
        }
        d.deviceName = codec.empty() ? L"" : TF(S::D_Probably, codec.c_str());
        d.fields.push_back({ L"DEV_" + devHex, T(S::D_Codec), devHex + (codec.empty() ? L"" : L" = " + d.deviceName) });
    }
    if (d.hasSub) {
        d.subVendorName = g_db.PciVendor(d.subVen);
        d.fields.push_back({ L"SUBSYS_" + Hex(d.subVen, 4) + Hex(d.subDev, 4), T(S::D_SubVendor), Named(d.subVen, 4, d.subVendorName) });
    }
    d.fields.insert(d.fields.end(), tmp.fields.begin(), tmp.fields.end());
    if (d.ven == 0x8086 || d.ven == 0x1002 || d.ven == 0x10DE)
        d.hints.push_back(T(S::H_HdmiAudio));
    else if (!codec.empty())
        d.hints.push_back(TF(S::H_RealtekCodec, codec.c_str()));
    else
        d.hints.push_back(T(S::H_HdAudio));
    if (d.hasSub && d.subVen != d.ven && d.subVen != 0 && !d.subVendorName.empty())
        d.hints.push_back(TF(S::H_PciOem, ShortVendor(d.subVendorName).c_str()));
}

// ---------------------------------------------------------------- ACPI -----
bool LooksLikeAcpiId(const std::wstring& s)
{
    if (s.size() != 7 && s.size() != 8) return false;
    for (wchar_t c : s) if (!std::iswalnum(c)) return false;
    // last four characters are hex digits
    for (size_t i = s.size() - 4; i < s.size(); ++i) if (!std::iswxdigit(s[i])) return false;
    return true;
}

void DecodeAcpi(DecodedId& d, const std::wstring& restIn)
{
    std::wstring rest = Upper(restIn);
    if (!rest.empty() && rest[0] == L'*') rest = rest.substr(1);

    // Processors: ACPI\GenuineIntel_-_Intel64_Family_6_Model_154
    if (rest.find(L"GENUINEINTEL") != std::wstring::npos || rest.find(L"AUTHENTICAMD") != std::wstring::npos) {
        d.vendorName = rest.find(L"GENUINEINTEL") != std::wstring::npos ? L"Intel" : L"AMD";
        d.deviceName = L"Processor (" + util::ReplaceAll(restIn, L"_", L" ") + L")";
        Field(d, restIn, S::D_Device, d.deviceName);
        d.hints.push_back(T(S::H_AcpiStd));
        return;
    }

    std::wstring id = rest;
    if (rest.find(L"VEN_") == 0) {
        auto toks = Tokenize(rest);
        std::wstring v, dv;
        for (auto& t : toks) {
            if (t.key == L"VEN") v = t.val;
            else if (t.key == L"DEV") dv = t.val;
        }
        id = v + dv;
    }
    d.acpiId = id;
    if (!LooksLikeAcpiId(id)) {
        // ACPI\ThermalZone, ACPI\FixedButton, ...
        d.deviceName = util::ReplaceAll(restIn, L"_", L" ");
        Field(d, restIn, S::D_AcpiId, d.deviceName);
        d.hints.push_back(T(S::H_AcpiStd));
        return;
    }

    std::wstring prefix;
    bool pciStyle = id.size() == 8 && util::IsHex(id.substr(0, 4));
    if (pciStyle) {
        uint32_t v;
        util::ParseHex(id.substr(0, 4), v);
        prefix = id.substr(0, 4);
        d.vendorName = g_db.PciVendor(v);
    } else {
        prefix = id.substr(0, id.size() - 4);
        d.vendorName = prefix == L"ACPI" ? L"ACPI specification (UEFI Forum)" : g_db.PnpVendor(prefix);
    }
    d.deviceName = g_db.AcpiDevice(id);
    Field(d, prefix, S::D_Vendor, prefix + L" = " + (d.vendorName.empty() ? std::wstring(T(S::D_Unknown)) : d.vendorName));
    Field(d, id, S::D_AcpiId, id + L" = " + (d.deviceName.empty() ? std::wstring(T(S::D_Unknown)) : d.deviceName));

    static const wchar_t* inputPrefixes[] = { L"ELAN", L"ETD", L"SYNA", L"SYN", L"ALPS", L"ALP", L"WCOM", L"ATML", L"GDIX", L"DLL" };
    static const wchar_t* oemPrefixes[] = { L"HPQ", L"LEN", L"IDEA", L"VPC", L"DELL", L"ATK", L"TOS", L"FUJ", L"SNY", L"MSHW", L"ASUS", L"SMO" };
    bool done = false;
    if (id == L"PNP0C50") { d.hints.push_back(T(S::H_Input)); done = true; }
    for (auto p : inputPrefixes) if (!done && prefix == p) { d.hints.push_back(T(S::H_Input)); done = true; }
    if (!done && (prefix == L"INT" || prefix == L"INTC")) { d.hints.push_back(T(S::H_IntelPlatform)); done = true; }
    if (!done && prefix == L"AMDI") { d.hints.push_back(T(S::H_AmdPlatform)); done = true; }
    for (auto p : oemPrefixes) if (!done && prefix == p) { d.hints.push_back(T(S::H_AcpiOem)); done = true; }
    if (!done && (prefix == L"PNP" || prefix == L"ACPI" || prefix == L"MSFT")) { d.hints.push_back(T(S::H_AcpiStd)); done = true; }
}

// ---------------------------------------------------------------- misc -----
void DecodeMonitor(DecodedId& d, const std::wstring& rest)
{
    std::wstring u = Upper(rest);
    if (u.size() == 7 && std::iswalpha(u[0]) && std::iswalpha(u[1]) && std::iswalpha(u[2]) && util::IsHex(u.substr(3))) {
        d.vendorName = g_db.PnpVendor(u.substr(0, 3));
        Field(d, u.substr(0, 3), S::D_Vendor, u.substr(0, 3) + L" = " + (d.vendorName.empty() ? std::wstring(T(S::D_Unknown)) : d.vendorName));
        Field(d, u.substr(3), S::D_Product, u.substr(3));
        d.deviceName = L"Monitor " + u.substr(3);
        d.acpiId = u;
    } else {
        Field(d, rest, S::D_Device, util::ReplaceAll(rest, L"_", L" "));
    }
    d.hints.push_back(T(S::H_Monitor));
}

std::wstring Spaced(const std::wstring& s)
{
    std::wstring r;
    bool sp = false;
    for (wchar_t c : s) {
        if (c == L'_' || c == L' ') { if (!r.empty()) sp = true; continue; }
        if (sp) { r += L' '; sp = false; }
        r += c;
    }
    return r;
}

void DecodeStorage(DecodedId& d, const std::wstring& rest)
{
    std::wstring u = Upper(rest);
    if (u.find(L"&VEN_") != std::wstring::npos || u.find(L"&PROD_") != std::wstring::npos) {
        for (auto& t : Tokenize(rest)) {
            if (t.key == L"VEN") Field(d, t.raw, S::D_Vendor, Spaced(t.val));
            else if (t.key == L"PROD") { d.deviceName = Spaced(t.val); Field(d, t.raw, S::D_Product, d.deviceName); }
            else if (t.key == L"REV") Field(d, t.raw, S::D_Revision, t.val);
            else Field(d, t.raw, S::D_Type, t.raw);
        }
        return;
    }
    static const wchar_t* types[] = { L"Disk", L"CdRom", L"Sequential", L"Changer", L"Processor", L"Optical",
                                      L"Enclosure", L"Array", L"Other", L"Worm", L"Scanner", L"Printer", L"GenDisk", L"GenCdRom" };
    for (auto t : types) {
        if (util::StartsWithI(rest, t)) {
            Field(d, t, S::D_Type, t);
            std::wstring prod = Spaced(rest.substr(wcslen(t)));
            if (!prod.empty()) { d.deviceName = prod; Field(d, L"", S::D_Product, prod); }
            return;
        }
    }
    d.deviceName = Spaced(rest);
    Field(d, rest, S::D_Product, d.deviceName);
}

std::wstring SwdName(const std::wstring& seg)
{
    struct E { const wchar_t* k; const wchar_t* n; };
    static const E table[] = {
        { L"MMDEVAPI", L"Audio endpoint (speaker / microphone)" }, { L"PRINTENUM", L"Printer queue" },
        { L"WPDBUSENUM", L"Portable device / storage volume (WPD/MTP)" },
        { L"DAFUPNPPROVIDER", L"Network device found via UPnP (media server, TV, router)" },
        { L"DAFWSDPROVIDER", L"Network device found via WSD (printer / scanner)" },
        { L"RADIO", L"Wireless radio switch" }, { L"MSRRAS", L"RAS / VPN miniport" },
        { L"IP_TUNNEL_VBUS", L"IP tunnel adapter" }, { L"DRIVERENUM", L"Driver extension component" },
        { L"SOFTWARECOMPONENT", L"Software component of a driver package" },
    };
    for (auto& e : table) if (util::EqualsI(seg, e.k)) return e.n;
    return L"";
}

void DecodeGenericTokens(DecodedId& d, const std::vector<Tok>& toks)
{
    for (auto& t : toks) Field(d, t.raw, S::D_Type, L"");
}

bool HasKey(const std::vector<Tok>& toks, const wchar_t* key)
{
    for (auto& t : toks) if (t.key == key) return true;
    return false;
}

std::wstring HidCompat(const std::wstring& u)
{
    if (u == L"HID_DEVICE_SYSTEM_KEYBOARD") return L"Keyboard";
    if (u == L"HID_DEVICE_SYSTEM_MOUSE") return L"Mouse";
    if (u == L"HID_DEVICE_SYSTEM_CONSUMER") return L"Consumer control (media keys)";
    if (u == L"HID_DEVICE_SYSTEM_CONTROL") return L"System control (power / sleep keys)";
    if (u == L"HID_DEVICE_SYSTEM_GAME") return L"Game controller";
    if (u == L"HID_DEVICE") return L"Generic HID device";
    return L"";
}

} // namespace

// =========================================================================
DecodedId DecodeId(const std::wstring& idIn)
{
    DecodedId d;
    std::wstring id = util::Trim(idIn);
    if (id.size() >= 2 && id.front() == L'"' && id.back() == L'"') id = id.substr(1, id.size() - 2);
    d.input = id;
    if (id.empty()) { d.busDesc = T(S::D_Empty); return d; }

    // split enumerator \ id \ instance
    std::wstring enumr, rest, instance;
    size_t bs = id.find(L'\\');
    if (bs != std::wstring::npos) {
        enumr = Upper(id.substr(0, bs));
        rest = id.substr(bs + 1);
        // the ID part itself never contains a backslash except for {GUID}-based enumerators
        size_t bs2 = rest.find(L'\\');
        if (bs2 != std::wstring::npos) { instance = rest.substr(bs2 + 1); rest = rest.substr(0, bs2); }
    } else {
        rest = id;
    }
    d.enumerator = enumr;
    d.normalized = enumr.empty() ? rest : enumr + L"\\" + rest;
    std::wstring urest = Upper(rest);
    auto toks = Tokenize(rest);

    if (enumr.empty()) {
        // IDs without an enumerator
        std::wstring u = urest;
        if (!u.empty() && u[0] == L'*') {
            d.kind = IdKind::Acpi; d.busDesc = T(S::B_ACPI); d.enumerator = L"ACPI";
            DecodeAcpi(d, rest);
        } else if (u.rfind(L"HID_DEVICE", 0) == 0) {
            d.kind = IdKind::Other; d.busDesc = T(S::B_COMPAT);
            std::wstring n = HidCompat(u);
            if (u.find(L"UP:") != std::wstring::npos) DecodeUsb(d, Tokenize(u.substr(u.find(L"UP:"))));
            if (!n.empty()) { d.deviceName = n; Field(d, rest, S::D_Device, n); }
        } else if (HasKey(toks, L"VEN") && HasKey(toks, L"DEV")) {
            d.kind = IdKind::Pci; d.busDesc = T(S::B_PCI); d.enumerator = L"PCI";
            DecodePci(d, toks);
        } else if (HasKey(toks, L"VID") && HasKey(toks, L"PID")) {
            d.kind = IdKind::Usb; d.busDesc = T(S::B_USB); d.enumerator = L"USB";
            DecodeUsb(d, toks);
        } else {
            // "8086:1E3A", "8086 1E3A", "8086-1E3A"
            std::wstring a, b;
            if (u.size() == 9 && (u[4] == L':' || u[4] == L' ' || u[4] == L'-')) { a = u.substr(0, 4); b = u.substr(5, 4); }
            uint32_t va, vb;
            if (Hex4(a, va) && Hex4(b, vb)) {
                d.kind = IdKind::Pci; d.busDesc = T(S::B_PCI); d.enumerator = L"PCI";
                d.ven = va; d.dev = vb; d.hasVen = d.hasDev = true;
                d.vendorName = g_db.PciVendor(va);
                d.deviceName = g_db.PciDevice(va, vb);
                d.fields.push_back({ L"", T(S::D_AsPci), L"" });
                Field(d, a, S::D_Vendor, Named(va, 4, d.vendorName));
                Field(d, b, S::D_Device, Named(vb, 4, d.deviceName));
                std::wstring uv = g_db.UsbVendor(va), ud = g_db.UsbDevice(va, vb);
                d.fields.push_back({ L"", T(S::D_AsUsb), L"" });
                Field(d, a, S::D_Vendor, Named(va, 4, uv));
                Field(d, b, S::D_Product, Named(vb, 4, ud));
                if (d.deviceName.empty() && !ud.empty()) {
                    // the USB interpretation is the better one
                    d.kind = IdKind::Usb; d.busDesc = T(S::B_USB); d.enumerator = L"USB"; d.usbNamespace = true;
                    d.vendorName = uv; d.deviceName = ud;
                }
            } else if (LooksLikeAcpiId(u)) {
                d.kind = IdKind::Acpi; d.busDesc = T(S::B_ACPI); d.enumerator = L"ACPI";
                DecodeAcpi(d, rest);
            } else {
                d.kind = IdKind::Other; d.busDesc = T(S::D_NotRecognized);
                DecodeGenericTokens(d, toks);
            }
        }
    }
    else if (enumr == L"PCI") { d.kind = IdKind::Pci; d.busDesc = T(S::B_PCI); DecodePci(d, toks); }
    else if (enumr == L"USB" || enumr == L"USB4") {
        d.kind = IdKind::Usb; d.busDesc = T(S::B_USB);
        if (urest.rfind(L"ROOT_HUB", 0) == 0) { d.deviceName = L"USB root hub"; Field(d, rest, S::D_Device, d.deviceName); }
        else if (urest == L"COMPOSITE") { d.deviceName = L"USB composite device"; Field(d, rest, S::D_Device, d.deviceName); }
        else DecodeUsb(d, toks);
    }
    else if (enumr == L"HID") {
        d.kind = IdKind::Usb; d.busDesc = T(S::B_HID);
        if (!urest.empty() && urest[0] == L'{') DecodeBluetooth(d, rest);
        else DecodeUsb(d, toks);
        if (!d.hasVen) d.kind = IdKind::Other;
    }
    else if (enumr == L"HDAUDIO" || enumr == L"INTELAUDIO") {
        d.kind = IdKind::HdAudio;
        d.busDesc = T(enumr == L"HDAUDIO" ? S::B_HDAUDIO : S::B_INTELAUDIO);
        DecodeHdAudio(d, toks);
    }
    else if (enumr == L"ACPI" || enumr == L"ACPI_HAL") { d.kind = IdKind::Acpi; d.busDesc = T(S::B_ACPI); DecodeAcpi(d, rest); }
    else if (enumr == L"DISPLAY" || enumr == L"MONITOR") { d.kind = IdKind::Monitor; d.busDesc = T(S::B_DISPLAY); DecodeMonitor(d, rest); }
    else if (enumr == L"BTHENUM" || enumr == L"BTHLE" || enumr == L"BTHLEDEVICE" || enumr == L"BTHHFENUM" || enumr == L"BTH") {
        d.kind = IdKind::Bluetooth; d.busDesc = T(S::B_BTH);
        DecodeBluetooth(d, rest);
        if (d.fields.empty()) DecodeGenericTokens(d, toks);
    }
    else if (enumr == L"SCSI" || enumr == L"IDE" || enumr == L"SBP2" || enumr == L"NVME" || enumr == L"RAID") {
        d.kind = IdKind::Storage; d.busDesc = T(S::B_STORAGE); DecodeStorage(d, rest);
    }
    else if (enumr == L"USBSTOR" || enumr == L"UASPSTOR") { d.kind = IdKind::Storage; d.busDesc = T(S::B_USBSTOR); DecodeStorage(d, rest); }
    else if (enumr == L"STORAGE") { d.kind = IdKind::Storage; d.busDesc = T(S::B_VOLUME); Field(d, rest, S::D_Type, rest); }
    else if (enumr == L"SWD" || enumr == L"SW" || enumr == L"UMB") {
        d.kind = IdKind::Software; d.busDesc = T(S::B_SWD);
        std::wstring n = SwdName(rest);
        if (!n.empty()) d.deviceName = n;
        Field(d, rest, S::D_Device, n.empty() ? rest : n);
        d.hints.push_back(T(S::H_Swd));
    }
    else if (enumr == L"ROOT" || enumr == L"HTREE") {
        d.kind = IdKind::Virtual; d.busDesc = T(S::B_ROOT);
        Field(d, rest, S::D_Device, rest);
        d.hints.push_back(T(S::H_Root));
    }
    else if (enumr == L"UEFI") {
        d.kind = IdKind::Firmware; d.busDesc = T(S::B_UEFI);
        Field(d, rest, S::D_Device, rest);
        d.hints.push_back(T(S::H_Uefi));
    }
    else if (enumr == L"SD" || enumr == L"SDIO") {
        d.kind = IdKind::Other; d.busDesc = T(S::B_SD);
        for (auto& t : toks) {
            uint32_t v;
            if (t.key == L"VID" && Hex4(t.val, v)) {
                std::wstring n = v == 0x02D0 ? L"Broadcom" : v == 0x024C ? L"Realtek" : v == 0x0271 ? L"Qualcomm Atheros" : L"";
                d.vendorName = n;
                Field(d, t.raw, S::D_Vendor, Named(v, 4, n));
            } else if (t.key == L"PID") Field(d, t.raw, S::D_Product, t.val);
            else Field(d, t.raw, S::D_Type, L"");
        }
    }
    else {
        // unknown enumerator: interpret the usual tokens anyway
        d.busDesc = TF(S::B_GENERIC, enumr.c_str());
        if (HasKey(toks, L"VEN") && HasKey(toks, L"DEV")) { d.kind = IdKind::Pci; DecodePci(d, toks); }
        else if (HasKey(toks, L"VID") && HasKey(toks, L"PID")) { d.kind = IdKind::Usb; DecodeUsb(d, toks); }
        else if (urest.find(L"VID&") != std::wstring::npos) { d.kind = IdKind::Bluetooth; DecodeBluetooth(d, rest); }
        else { d.kind = IdKind::Other; DecodeGenericTokens(d, toks); }
    }

    if (!instance.empty()) d.fields.push_back({ L"\\" + instance, T(S::D_Instance), L"" });
    return d;
}

std::wstring DecodedId::BestName() const
{
    // ACPI table entries already describe the device including its vendor
    if (kind == IdKind::Acpi && !deviceName.empty()) return deviceName;
    if (!deviceName.empty()) {
        if (vendorName.empty()) return deviceName;
        std::wstring v = ShortVendor(vendorName);
        if (util::StartsWithI(deviceName, v)) return deviceName;
        return v + L" " + deviceName;
    }
    if (!vendorName.empty()) {
        if (hasDev) return ShortVendor(vendorName) + L" - " + T(S::D_Device) + L" " + Hex(dev, 4) + L" (?)";
        return ShortVendor(vendorName) + L" (?)";
    }
    return L"";
}

std::wstring DecodedId::ShortQuery() const
{
    if (hasVen && hasDev) {
        if (usbNamespace) return L"VID_" + Hex(ven, 4) + L"&PID_" + Hex(dev, 4);
        return L"VEN_" + Hex(ven, 4) + L"&DEV_" + Hex(dev, 4);
    }
    if (!acpiId.empty()) return acpiId;
    return Upper(normalized);
}

std::wstring DecodedId::FullQuery() const
{
    if (kind == IdKind::Pci && hasVen && hasDev && !usbNamespace) {
        std::wstring q = L"PCI\\VEN_" + Hex(ven, 4) + L"&DEV_" + Hex(dev, 4);
        if (hasSub) q += L"&SUBSYS_" + Hex(subDev, 4) + Hex(subVen, 4);
        return q;
    }
    if (kind == IdKind::Usb && hasVen && hasDev && usbNamespace && (enumerator == L"USB" || enumerator == L"HID"))
        return enumerator + L"\\VID_" + Hex(ven, 4) + L"&PID_" + Hex(dev, 4);
    if (kind == IdKind::Acpi && !acpiId.empty()) return L"ACPI\\" + acpiId;
    if (kind == IdKind::HdAudio && hasVen && hasDev) {
        std::wstring q = enumerator + L"\\FUNC_01&VEN_" + Hex(ven, 4) + L"&DEV_" + Hex(dev, 4);
        if (hasSub) q += L"&SUBSYS_" + Hex(subVen, 4) + Hex(subDev, 4);
        return q;
    }
    return Upper(normalized);
}

std::wstring DecodedToText(const DecodedId& d, const std::wstring& indent)
{
    std::wstring r;
    r += indent + d.input + L"\r\n";
    std::wstring bus = d.enumerator.empty() ? d.busDesc : d.enumerator + L" - " + d.busDesc;
    r += indent + L"  " + util::Format(L"%-20ls", T(S::D_Bus)) + bus + L"\r\n";
    for (auto& f : d.fields) {
        std::wstring tok = f.token;
        if (tok.size() > 20) {
            r += indent + L"  " + tok + L"\r\n";
            tok.clear();
        }
        if (f.value.empty())
            r += indent + L"  " + util::Format(L"%-20ls", tok.c_str()) + f.label + L"\r\n";
        else
            r += indent + L"  " + util::Format(L"%-20ls", tok.c_str()) + f.label + L": " + f.value + L"\r\n";
    }
    std::wstring best = d.BestName();
    if (!best.empty()) r += indent + L"  => " + T(S::D_Probable) + L": " + best + L"\r\n";
    for (auto& h : d.hints) r += indent + L"  " + T(S::D_Hint) + L": " + h + L"\r\n";
    return r;
}

std::wstring DecodeText(const std::wstring& text)
{
    std::wstring r;
    std::wstring norm = util::ReplaceAll(util::ReplaceAll(text, L"\r", L""), L";", L"\n");
    for (auto& line : util::Split(norm, L'\n')) {
        std::wstring l = util::Trim(line);
        if (l.empty()) continue;
        if (!r.empty()) r += L"\r\n";
        r += DecodedToText(DecodeId(l));
    }
    return r;
}
