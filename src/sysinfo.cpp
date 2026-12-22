// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - computer / mainboard identification (SMBIOS)
// Copyright (c) 2026 Markus Debus
#include "sysinfo.h"
#include "lang.h"
#include <algorithm>

namespace {

struct RawSmbios {
    BYTE  used20CallingMethod;
    BYTE  majorVersion;
    BYTE  minorVersion;
    BYTE  dmiRevision;
    DWORD length;
    BYTE  data[1];
};

std::wstring SmbiosString(const BYTE* structure, const BYTE* end, BYTE index)
{
    if (index == 0) return L"";
    BYTE len = structure[1];
    const char* s = (const char*)structure + len;
    for (BYTE i = 1; (const BYTE*)s < end && *s; ++i) {
        size_t n = strnlen(s, (size_t)(end - (const BYTE*)s));
        if (i == index) return util::Trim(util::Utf8ToWide(s, n));
        s += n + 1;
    }
    return L"";
}

std::wstring RegValue(HKEY root, const wchar_t* path, const wchar_t* name)
{
    wchar_t buf[512];
    DWORD size = sizeof(buf), type = 0;
    HKEY k;
    if (RegOpenKeyExW(root, path, 0, KEY_READ | KEY_WOW64_64KEY, &k) != ERROR_SUCCESS) return L"";
    LONG rc = RegQueryValueExW(k, name, nullptr, &type, (BYTE*)buf, &size);
    RegCloseKey(k);
    if (rc != ERROR_SUCCESS) return L"";
    if (type == REG_DWORD) { DWORD dw; memcpy(&dw, buf, sizeof(dw)); return util::Format(L"%lu", dw); }
    if (type != REG_SZ && type != REG_EXPAND_SZ) return L"";
    buf[std::min<size_t>(size / sizeof(wchar_t), 511)] = 0;
    return util::Trim(buf);
}

void ReadSmbios(SystemInfo& si)
{
    const DWORD sig = 0x52534D42; // 'RSMB'
    UINT size = GetSystemFirmwareTable(sig, 0, nullptr, 0);
    if (size == 0 || size > 1024 * 1024) return;
    std::vector<BYTE> buf(size);
    if (GetSystemFirmwareTable(sig, 0, buf.data(), size) != size) return;
    const RawSmbios* raw = (const RawSmbios*)buf.data();
    const BYTE* p = raw->data;
    const BYTE* end = buf.data() + size;
    if (raw->length < size) end = raw->data + raw->length;

    while (p + 4 <= end) {
        BYTE type = p[0], len = p[1];
        if (len < 4 || p + len > end) break;
        switch (type) {
        case 0:
            si.biosVendor = SmbiosString(p, end, len > 0x04 ? p[0x04] : 0);
            si.biosVersion = SmbiosString(p, end, len > 0x05 ? p[0x05] : 0);
            si.biosDate = SmbiosString(p, end, len > 0x08 ? p[0x08] : 0);
            break;
        case 1:
            si.sysVendor = SmbiosString(p, end, len > 0x04 ? p[0x04] : 0);
            si.sysProduct = SmbiosString(p, end, len > 0x05 ? p[0x05] : 0);
            si.sysVersion = SmbiosString(p, end, len > 0x06 ? p[0x06] : 0);
            si.sysSerial = SmbiosString(p, end, len > 0x07 ? p[0x07] : 0);
            if (len > 0x19) si.sysSku = SmbiosString(p, end, p[0x19]);
            if (len > 0x1A) si.sysFamily = SmbiosString(p, end, p[0x1A]);
            break;
        case 2:
            if (si.boardVendor.empty() && si.boardProduct.empty()) {
                si.boardVendor = SmbiosString(p, end, len > 0x04 ? p[0x04] : 0);
                si.boardProduct = SmbiosString(p, end, len > 0x05 ? p[0x05] : 0);
                si.boardVersion = SmbiosString(p, end, len > 0x06 ? p[0x06] : 0);
                si.boardSerial = SmbiosString(p, end, len > 0x07 ? p[0x07] : 0);
            }
            break;
        case 3:
            if (si.chassisType == 0 && len > 0x05) si.chassisType = p[0x05] & 0x7F;
            break;
        }
        if (type == 127) break;
        // skip the formatted area and the string set (terminated by two zero bytes)
        const BYTE* s = p + len;
        while (s + 1 < end && !(s[0] == 0 && s[1] == 0)) ++s;
        p = s + 2;
    }
}

void ReadRegistryFallback(SystemInfo& si)
{
    const wchar_t* path = L"HARDWARE\\DESCRIPTION\\System\\BIOS";
    auto fill = [&](std::wstring& dst, const wchar_t* name) {
        if (dst.empty()) dst = RegValue(HKEY_LOCAL_MACHINE, path, name);
    };
    fill(si.sysVendor, L"SystemManufacturer");
    fill(si.sysProduct, L"SystemProductName");
    fill(si.sysVersion, L"SystemVersion");
    fill(si.sysSku, L"SystemSKU");
    fill(si.sysFamily, L"SystemFamily");
    fill(si.boardVendor, L"BaseBoardManufacturer");
    fill(si.boardProduct, L"BaseBoardProduct");
    fill(si.boardVersion, L"BaseBoardVersion");
    fill(si.biosVendor, L"BIOSVendor");
    fill(si.biosVersion, L"BIOSVersion");
    fill(si.biosDate, L"BIOSReleaseDate");
}

std::wstring ReadOsName()
{
    const wchar_t* path = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";
    std::wstring name = RegValue(HKEY_LOCAL_MACHINE, path, L"ProductName");
    std::wstring disp = RegValue(HKEY_LOCAL_MACHINE, path, L"DisplayVersion");
    if (disp.empty()) disp = RegValue(HKEY_LOCAL_MACHINE, path, L"ReleaseId");
    std::wstring build = RegValue(HKEY_LOCAL_MACHINE, path, L"CurrentBuildNumber");
    std::wstring ubr = RegValue(HKEY_LOCAL_MACHINE, path, L"UBR");
    unsigned long b = wcstoul(build.c_str(), nullptr, 10);
    // Windows 11 still reports "Windows 10" in ProductName
    if (b >= 22000 && util::StartsWithI(name, L"Windows 10")) name = L"Windows 11" + name.substr(10);
    SYSTEM_INFO sys;
    GetNativeSystemInfo(&sys);
    const wchar_t* arch = sys.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64 ? L"x64"
                        : sys.wProcessorArchitecture == 12 /* ARM64 */ ? L"ARM64" : L"x86";
    std::wstring r = name.empty() ? L"Windows" : name;
    if (!disp.empty()) r += L" " + disp;
    if (!build.empty()) r += L" (" + build + (ubr.empty() ? L"" : L"." + ubr) + L")";
    r += L" ";
    r += arch;
    return r;
}

bool IsVirtualVendor(const SystemInfo& si)
{
    const std::wstring all = si.sysVendor + L"|" + si.sysProduct + L"|" + si.boardVendor + L"|" + si.biosVendor;
    static const wchar_t* keys[] = { L"VMware", L"VirtualBox", L"innotek", L"QEMU", L"KVM", L"Xen", L"Parallels",
                                     L"Bochs", L"Virtual Machine", L"Hyper-V", L"BHYVE" };
    for (auto k : keys) if (util::ContainsI(all, k)) return true;
    return false;
}

bool IsVendor(const std::wstring& v, const wchar_t* key) { return util::ContainsI(v, key); }

} // namespace

bool IsPlaceholder(const std::wstring& sIn)
{
    std::wstring s = util::Trim(sIn);
    if (s.empty()) return true;
    static const wchar_t* ph[] = { L"To Be Filled By O.E.M.", L"To be filled by O.E.M.", L"Default string", L"System Product Name",
                                   L"System manufacturer", L"System Manufacturer", L"System Version", L"System Serial Number",
                                   L"Base Board Serial Number", L"Chassis Serial Number", L"Not Applicable", L"Not Specified",
                                   L"N/A", L"NA", L"None", L"INVALID", L"0123456789", L"123456789", L"xxxxxxxxxx", L"Type1Sku0",
                                   L"Type2 - Board Serial Number", L"OEM", L"O.E.M.", L"SKU", L"Default", L"Unknown" };
    for (auto p : ph) if (util::EqualsI(s, p)) return true;
    bool allSame = true;
    for (wchar_t c : s) if (c != s[0]) { allSame = false; break; }
    if (allSame && (s[0] == L'0' || s[0] == L'F' || s[0] == L'f' || s[0] == L' ' || s[0] == L'.' || s[0] == L'X' || s[0] == L'x')) return true;
    return false;
}

SystemInfo ReadSystemInfo()
{
    SystemInfo si;
    ReadSmbios(si);
    ReadRegistryFallback(si);
    std::wstring* fields[] = { &si.sysVendor, &si.sysProduct, &si.sysVersion, &si.sysSerial, &si.sysSku, &si.sysFamily,
                               &si.boardVendor, &si.boardProduct, &si.boardVersion, &si.boardSerial };
    for (auto f : fields) if (IsPlaceholder(*f)) f->clear();
    si.osName = ReadOsName();
    si.isVirtual = IsVirtualVendor(si);
    si.useBoard = (si.sysVendor.empty() || si.sysProduct.empty()) && !si.boardVendor.empty();
    // Self-built PCs often report the board vendor as system vendor with a placeholder product
    if (!si.useBoard && !si.boardVendor.empty() && !si.boardProduct.empty() &&
        util::EqualsI(si.sysProduct, si.boardProduct) == false &&
        (IsVendor(si.sysVendor, L"ASUS") || IsVendor(si.sysVendor, L"Micro-Star") || IsVendor(si.sysVendor, L"Gigabyte") ||
         IsVendor(si.sysVendor, L"ASRock")) && si.chassisType != 8 && si.chassisType != 9 && si.chassisType != 10 &&
        si.chassisType != 14 && si.chassisType != 31 && si.chassisType != 32 && si.sysProduct.find(L' ') == std::wstring::npos) {
        // desktop boards of these vendors report a board code (e.g. MS-7C56) as product - search by board instead
        si.useBoard = true;
    }
    return si;
}

std::wstring SystemInfo::FormFactor() const
{
    if (isVirtual) return T(S::I_Virtual);
    switch (chassisType) {
    case 8: case 9: case 10: case 14: return T(S::I_Notebook);
    case 30: case 31: case 32: case 11: return T(S::I_Tablet);
    case 13: return T(S::I_AllInOne);
    case 3: case 4: case 5: case 6: case 7: case 15: case 16: case 24: return T(S::I_Desktop);
    case 17: case 23: case 25: case 28: case 29: return T(S::I_Server);
    case 35: case 36: return T(S::I_MiniPc);
    default: return L"";
    }
}

std::wstring SystemInfo::ModelName() const
{
    // Lenovo reports the machine type (e.g. 21AHCTO1WW) as product and the marketing name as version
    if (IsVendor(sysVendor, L"LENOVO") && !sysVersion.empty() && !util::EqualsI(sysVersion, sysProduct))
        return sysVersion + (sysProduct.empty() ? L"" : L" (" + sysProduct + L")");
    std::wstring m = sysProduct;
    if (!sysSku.empty() && !util::EqualsI(sysSku, sysProduct) && (IsVendor(sysVendor, L"HP") || IsVendor(sysVendor, L"Hewlett")))
        m += L" (" + sysSku + L")";
    return m;
}

std::wstring SystemInfo::SupportVendor() const
{
    if (useBoard) return boardVendor;
    return sysVendor.empty() ? boardVendor : sysVendor;
}

std::wstring SystemInfo::SupportModel() const
{
    if (useBoard) return boardProduct;
    if (IsVendor(sysVendor, L"LENOVO") && !sysVersion.empty()) return sysVersion;
    return sysProduct.empty() ? boardProduct : sysProduct;
}

std::wstring SystemInfo::Serial() const
{
    if (useBoard) return boardSerial;
    return sysSerial;
}

std::wstring SystemInfo::ComputerLine() const
{
    std::wstring r = std::wstring(T(S::I_Computer)) + L":  ";
    std::wstring model = ModelName();
    if (sysVendor.empty() && model.empty()) r += T(S::I_Unknown);
    else r += sysVendor + (model.empty() ? L"" : L" " + model);
    std::wstring ff = FormFactor();
    if (!ff.empty()) r += L"   \x2022   " + ff;
    if (!sysSerial.empty()) r += L"   \x2022   " + std::wstring(T(S::I_Serial)) + L" " + sysSerial;
    r += L"   \x2022   " + osName;
    return r;
}

std::wstring SystemInfo::BoardLine() const
{
    std::wstring r = std::wstring(T(S::I_Mainboard)) + L":  ";
    if (boardVendor.empty() && boardProduct.empty()) r += T(S::I_Unknown);
    else r += boardVendor + L" " + boardProduct + (boardVersion.empty() ? L"" : L" (" + boardVersion + L")");
    if (!biosVersion.empty())
        r += L"   \x2022   " + std::wstring(T(S::I_Bios)) + L" " + biosVersion + (biosDate.empty() ? L"" : L", " + biosDate) +
             (biosVendor.empty() ? L"" : L" (" + biosVendor + L")");
    if (useBoard) r += L"   \x2022   " + std::wstring(T(S::I_SelfBuilt));
    return r;
}

std::wstring SystemInfo::ToText() const
{
    std::wstring r;
    auto add = [&](const wchar_t* k, const std::wstring& v) { if (!v.empty()) r += util::Format(L"%-22ls", k) + v + L"\r\n"; };
    add(L"Computer name", util::ComputerName());
    add(L"Manufacturer", sysVendor);
    add(L"Model", ModelName());
    add(L"Family", sysFamily);
    add(L"SKU / product no.", sysSku);
    add(L"Serial / service tag", sysSerial);
    add(L"Form factor", FormFactor());
    add(L"Mainboard", util::Trim(boardVendor + L" " + boardProduct + (boardVersion.empty() ? L"" : L" (" + boardVersion + L")")));
    add(L"Mainboard serial", boardSerial);
    add(L"BIOS", util::Trim(biosVendor + L" " + biosVersion + (biosDate.empty() ? L"" : L", " + biosDate)));
    add(L"Windows", osName);
    return r;
}
