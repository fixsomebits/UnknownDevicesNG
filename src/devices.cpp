// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - device enumeration (SetupAPI / Configuration Manager)
// Copyright (c) 2026 Markus Debus
#include "devices.h"
#include "lang.h"
#include <initguid.h>
#include <devguid.h>
#include <devpkey.h>
#include <setupapi.h>
#include <cfgmgr32.h>
#include <algorithm>

namespace {

std::wstring RegString(HDEVINFO set, SP_DEVINFO_DATA& dev, DWORD prop)
{
    DWORD type = 0, size = 0;
    SetupDiGetDeviceRegistryPropertyW(set, &dev, prop, &type, nullptr, 0, &size);
    if (size == 0) return L"";
    std::vector<BYTE> buf(size + 4, 0);
    if (!SetupDiGetDeviceRegistryPropertyW(set, &dev, prop, &type, buf.data(), size, &size)) return L"";
    if (type != REG_SZ && type != REG_EXPAND_SZ) return L"";
    return util::Trim((const wchar_t*)buf.data());
}

std::vector<std::wstring> RegMultiString(HDEVINFO set, SP_DEVINFO_DATA& dev, DWORD prop)
{
    std::vector<std::wstring> r;
    DWORD type = 0, size = 0;
    SetupDiGetDeviceRegistryPropertyW(set, &dev, prop, &type, nullptr, 0, &size);
    if (size == 0) return r;
    std::vector<BYTE> buf(size + 4, 0);
    if (!SetupDiGetDeviceRegistryPropertyW(set, &dev, prop, &type, buf.data(), size, &size)) return r;
    if (type != REG_MULTI_SZ) return r;
    const wchar_t* p = (const wchar_t*)buf.data();
    const wchar_t* end = (const wchar_t*)(buf.data() + size);
    while (p < end && *p) {
        std::wstring s = p;
        r.push_back(s);
        p += s.size() + 1;
    }
    return r;
}

std::wstring PropString(HDEVINFO set, SP_DEVINFO_DATA& dev, const DEVPROPKEY& key)
{
    DEVPROPTYPE type = 0;
    DWORD size = 0;
    SetupDiGetDevicePropertyW(set, &dev, &key, &type, nullptr, 0, &size, 0);
    if (size == 0 || type != DEVPROP_TYPE_STRING) return L"";
    std::vector<BYTE> buf(size + 4, 0);
    if (!SetupDiGetDevicePropertyW(set, &dev, &key, &type, buf.data(), size, &size, 0)) return L"";
    return util::Trim((const wchar_t*)buf.data());
}

std::wstring PropDate(HDEVINFO set, SP_DEVINFO_DATA& dev, const DEVPROPKEY& key)
{
    DEVPROPTYPE type = 0;
    FILETIME ft{};
    DWORD size = 0;
    if (!SetupDiGetDevicePropertyW(set, &dev, &key, &type, (PBYTE)&ft, sizeof(ft), &size, 0) || type != DEVPROP_TYPE_FILETIME)
        return L"";
    SYSTEMTIME st;
    if (!FileTimeToSystemTime(&ft, &st)) return L"";
    return util::Format(L"%04u-%02u-%02u", st.wYear, st.wMonth, st.wDay);
}

bool IsDisplayClass(const DeviceInfo& d)
{
    return (d.hasClassGuid && IsEqualGUID(d.classGuid, GUID_DEVCLASS_DISPLAY)) || util::EqualsI(d.className, L"Display");
}

void Classify(DeviceInfo& d)
{
    if (!d.present) { d.state = DevState::NotPresent; return; }
    if ((d.status & DN_HAS_PROBLEM) && d.problem != 0) {
        d.state = (d.problem == CM_PROB_DISABLED) ? DevState::Disabled : DevState::Problem;
        return;
    }
    if (d.status & DN_HAS_PROBLEM) { d.state = DevState::Problem; return; }

    bool isRoot = util::StartsWithI(d.instanceId, L"ROOT\\");
    // Graphics adapter running on the Microsoft Basic Display Adapter driver
    if (IsDisplayClass(d) && !isRoot &&
        (util::EqualsI(d.service, L"BasicDisplay") || util::EqualsI(d.driverInf, L"display.inf"))) {
        d.state = DevState::Generic;
        d.genericReason = T(S::S_GenericDisplay);
        return;
    }
    // HD Audio codec running on the Microsoft "High Definition Audio Device" driver
    if (util::StartsWithI(d.instanceId, L"HDAUDIO\\FUNC_01") && util::EqualsI(d.driverInf, L"hdaudio.inf")) {
        d.state = DevState::Generic;
        d.genericReason = T(S::S_GenericAudio);
        return;
    }
    d.state = DevState::Ok;
}

void DecodeDevice(DeviceInfo& d)
{
    // Use the first hardware ID that resolves to a name; otherwise the first one
    bool found = false;
    for (auto& id : d.hardwareIds) {
        DecodedId x = DecodeId(id);
        if (!found) d.decoded = x;
        if (!x.deviceName.empty() || (!x.vendorName.empty() && x.kind != IdKind::Other)) { d.decoded = x; found = true; break; }
    }
    if (d.hardwareIds.empty()) {
        if (!d.compatibleIds.empty()) d.decoded = DecodeId(d.compatibleIds[0]);
        else d.decoded = DecodeId(d.instanceId);
    }
    // PCI class code / USB class comes from the compatible IDs
    if (!d.decoded.hasClass) {
        for (auto& id : d.compatibleIds) {
            DecodedId c = DecodeId(id);
            if (c.hasClass && !c.className.empty()) {
                d.decoded.hasClass = true;
                d.decoded.cls = c.cls; d.decoded.subCls = c.subCls; d.decoded.progIf = c.progIf;
                d.decoded.className = c.className;
                d.decoded.fields.push_back({ id, T(S::D_Class), c.className });
                // class-based hints (graphics, SMBus, ME) were not generated without a class
                if (d.decoded.kind == IdKind::Pci) {
                    DecodedId again = DecodeId(d.decoded.FullQuery() + L"&CC_" + util::Hex((uint32_t)c.cls, 2) +
                                               (c.subCls >= 0 ? util::Hex((uint32_t)c.subCls, 2) : L""));
                    for (auto& h : again.hints)
                        if (std::find(d.decoded.hints.begin(), d.decoded.hints.end(), h) == d.decoded.hints.end())
                            d.decoded.hints.push_back(h);
                }
                break;
            }
        }
    }
}

int StateOrder(DevState s)
{
    switch (s) {
    case DevState::Problem: return 0;
    case DevState::Generic: return 1;
    case DevState::Disabled: return 2;
    case DevState::Ok: return 3;
    default: return 4;
    }
}

} // namespace

std::wstring DeviceInfo::DisplayName() const
{
    if (!name.empty()) return name;
    std::wstring b = decoded.BestName();
    if (!b.empty()) return b;
    return T(S::S_UnknownDevice);
}

std::wstring DeviceInfo::StatusText() const
{
    std::wstring s;
    switch (state) {
    case DevState::Ok: s = T(S::S_Ok); break;
    case DevState::Generic: s = genericReason; break;
    case DevState::Disabled: s = T(S::S_Disabled); break;
    case DevState::NotPresent: s = T(S::S_NotPresent); break;
    case DevState::Problem:
        s = problem == CM_PROB_FAILED_INSTALL ? std::wstring(T(S::S_NoDriver)) : TF(S::S_Problem, (int)problem);
        break;
    }
    if (!wuOffers.empty()) s += L" \x2013 " + std::wstring(T(S::S_WuAvailable));
    return s;
}

std::vector<DeviceInfo> EnumerateDevices(bool includeNotPresent)
{
    std::vector<DeviceInfo> list;
    DWORD flags = DIGCF_ALLCLASSES | (includeNotPresent ? 0 : DIGCF_PRESENT);
    HDEVINFO set = SetupDiGetClassDevsW(nullptr, nullptr, nullptr, flags);
    if (set == INVALID_HANDLE_VALUE) return list;

    SP_DEVINFO_DATA dev{};
    dev.cbSize = sizeof(dev);
    for (DWORD i = 0; SetupDiEnumDeviceInfo(set, i, &dev); ++i) {
        DeviceInfo d;
        wchar_t idBuf[1024] = {};
        if (!SetupDiGetDeviceInstanceIdW(set, &dev, idBuf, 1023, nullptr)) continue;
        d.instanceId = idBuf;

        // skip pure software/infrastructure nodes that never need a hardware driver
        if (util::StartsWithI(d.instanceId, L"HTREE\\ROOT")) continue;

        std::wstring friendly = RegString(set, dev, SPDRP_FRIENDLYNAME);
        std::wstring desc = RegString(set, dev, SPDRP_DEVICEDESC);
        d.name = friendly.empty() ? desc : friendly;
        d.className = RegString(set, dev, SPDRP_CLASS);
        d.classGuid = dev.ClassGuid;
        static const GUID kNull{};
        d.hasClassGuid = !IsEqualGUID(dev.ClassGuid, kNull);
        d.manufacturer = RegString(set, dev, SPDRP_MFG);
        d.service = RegString(set, dev, SPDRP_SERVICE);
        d.location = RegString(set, dev, SPDRP_LOCATION_INFORMATION);
        d.hardwareIds = RegMultiString(set, dev, SPDRP_HARDWAREID);
        d.compatibleIds = RegMultiString(set, dev, SPDRP_COMPATIBLEIDS);

        d.driverProvider = PropString(set, dev, DEVPKEY_Device_DriverProvider);
        d.driverVersion = PropString(set, dev, DEVPKEY_Device_DriverVersion);
        d.driverDate = PropDate(set, dev, DEVPKEY_Device_DriverDate);
        d.driverInf = PropString(set, dev, DEVPKEY_Device_DriverInfPath);
        d.driverDesc = PropString(set, dev, DEVPKEY_Device_DriverDesc);

        ULONG status = 0, problem = 0;
        CONFIGRET cr = CM_Get_DevNode_Status(&status, &problem, dev.DevInst, 0);
        d.present = (cr == CR_SUCCESS);
        d.status = status;
        d.problem = problem;

        DecodeDevice(d);
        Classify(d);
        list.push_back(std::move(d));
    }
    SetupDiDestroyDeviceInfoList(set);

    std::stable_sort(list.begin(), list.end(), [](const DeviceInfo& a, const DeviceInfo& b) {
        int sa = StateOrder(a.state), sb = StateOrder(b.state);
        if (sa != sb) return sa < sb;
        int c = _wcsicmp(a.className.c_str(), b.className.c_str());
        if (c != 0) return c < 0;
        return _wcsicmp(a.DisplayName().c_str(), b.DisplayName().c_str()) < 0;
    });
    return list;
}

std::wstring DeviceDetails(const DeviceInfo& d, const std::wstring& supportVendor)
{
    std::wstring r;
    auto line = [&](S label, const std::wstring& value) {
        if (!value.empty()) r += util::Format(L"%-22ls", T(label)) + value + L"\r\n";
    };
    r += d.DisplayName() + L"\r\n";
    r += std::wstring(std::min<size_t>(d.DisplayName().size(), 70), L'=') + L"\r\n";
    line(S::DT_Status, d.StatusText());
    if (d.state == DevState::Problem || d.state == DevState::Disabled)
        r += util::Format(L"%-22ls", L"") + ProblemText(d.problem) + L"\r\n";
    line(S::C_Class, d.className);
    line(S::DT_InstanceId, d.instanceId);
    line(S::DT_Location, d.location);
    if (!d.driverProvider.empty() || !d.driverVersion.empty()) {
        std::wstring drv = d.driverProvider;
        if (!d.driverVersion.empty()) drv += L"  " + d.driverVersion;
        if (!d.driverDate.empty()) drv += L"  (" + d.driverDate + L")";
        line(S::DT_Driver, drv);
        line(S::DT_Inf, d.driverInf);
    } else {
        line(S::DT_Driver, T(S::DT_DriverNone));
    }
    line(S::DT_Service, d.service);

    if (!d.wuOffers.empty()) {
        r += L"\r\n" + std::wstring(T(S::DT_WuOffers)) + L":\r\n";
        for (auto& w : d.wuOffers) r += L"  - " + w + L"\r\n";
    }

    if (!d.hardwareIds.empty()) {
        r += L"\r\n" + std::wstring(T(S::DT_HwIds)) + L":\r\n";
        for (auto& id : d.hardwareIds) r += L"  " + id + L"\r\n";
    }
    if (!d.compatibleIds.empty()) {
        r += L"\r\n" + std::wstring(T(S::DT_CompatIds)) + L":\r\n";
        for (auto& id : d.compatibleIds) r += L"  " + id + L"\r\n";
    }

    r += L"\r\n" + std::wstring(T(S::DT_Decoded)) + L":\r\n";
    r += DecodedToText(d.decoded, L"  ");

    if (d.NeedsAttention()) {
        r += L"\r\n" + std::wstring(T(S::DT_Suggestion)) + L": ";
        if (!supportVendor.empty()) r += TF(S::DT_SuggestSupport, supportVendor.c_str());
        else r += T(S::DT_SuggestCatalog);
        r += L"\r\n";
    }
    return r;
}
