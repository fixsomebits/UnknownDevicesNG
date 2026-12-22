// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - reports (HTML / text / CSV)
// Copyright (c) 2026 Markus Debus
#include "report.h"
#include "lang.h"
#include "iddb.h"

namespace {

void Count(const std::vector<DeviceInfo>& devs, int& problems, int& generic)
{
    problems = generic = 0;
    for (auto& d : devs) {
        if (d.state == DevState::Problem) ++problems;
        else if (d.state == DevState::Generic) ++generic;
    }
}

const wchar_t* StateKey(DevState s)
{
    switch (s) {
    case DevState::Problem: return L"problem";
    case DevState::Generic: return L"generic";
    case DevState::Disabled: return L"disabled";
    case DevState::NotPresent: return L"notpresent";
    default: return L"ok";
    }
}

std::wstring Text(const std::vector<DeviceInfo>& devs, const SystemInfo& si, const std::wstring& sv, bool all)
{
    int pr, ge;
    Count(devs, pr, ge);
    std::wstring r;
    r += std::wstring(FSB_APP_NAME) + L" " + FSB_APP_VERSION + L" - " + T(S::R_Title) + L"\r\n";
    r += std::wstring(T(S::R_Created)) + L": " + util::NowIso() + L"\r\n\r\n";
    r += si.ToText() + L"\r\n";
    r += TF(S::R_Summary, (int)devs.size(), pr, ge) + L"\r\n\r\n";
    r += std::wstring(T(S::R_Attention)) + L"\r\n" + std::wstring(60, L'-') + L"\r\n";
    bool any = false;
    for (auto& d : devs) {
        if (!d.NeedsAttention()) continue;
        any = true;
        r += DeviceDetails(d, sv) + L"\r\n";
    }
    if (!any) r += std::wstring(T(S::R_None)) + L"\r\n\r\n";
    if (all) {
        r += std::wstring(T(S::R_AllDevices)) + L"\r\n" + std::wstring(60, L'-') + L"\r\n";
        for (auto& d : devs) {
            r += util::Format(L"%-28ls %-50ls %ls\r\n", d.StatusText().substr(0, 28).c_str(),
                              d.DisplayName().substr(0, 50).c_str(), d.PrimaryId().c_str());
        }
    }
    return r;
}

std::wstring Csv(const std::vector<DeviceInfo>& devs)
{
    const wchar_t sep = L';';
    std::wstring r;
    std::vector<std::wstring> head = { L"State", T(S::C_Name), T(S::C_Status), T(S::C_Class), T(S::C_Identified),
                                       T(S::C_HwId), T(S::C_DrvProvider), T(S::C_DrvVersion), T(S::C_DrvDate),
                                       T(S::DT_InstanceId) };
    for (size_t i = 0; i < head.size(); ++i) r += (i ? std::wstring(1, sep) : L"") + util::CsvField(head[i], sep);
    r += L"\r\n";
    for (auto& d : devs) {
        std::vector<std::wstring> f = { StateKey(d.state), d.DisplayName(), d.StatusText(), d.className, d.decoded.BestName(),
                                        d.PrimaryId(), d.driverProvider, d.driverVersion, d.driverDate, d.instanceId };
        for (size_t i = 0; i < f.size(); ++i) r += (i ? std::wstring(1, sep) : L"") + util::CsvField(f[i], sep);
        r += L"\r\n";
    }
    return r;
}

std::wstring Html(const std::vector<DeviceInfo>& devs, const SystemInfo& si, const std::wstring& sv, bool all)
{
    using util::HtmlEscape;
    int pr, ge;
    Count(devs, pr, ge);
    std::wstring r;
    r += L"<!DOCTYPE html>\n<html lang=\"";
    r += LangCode(GetLanguage());
    r += L"\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n";
    r += L"<title>" + HtmlEscape(std::wstring(T(S::R_Title)) + L" " + util::ComputerName()) + L"</title>\n";
    r += L"<style>\n"
         L"body{font-family:'Segoe UI',Arial,sans-serif;margin:24px;color:#1d2433;background:#f6f7f9}\n"
         L"h1{font-size:22px;margin:0 0 4px}h2{font-size:17px;margin:28px 0 8px}\n"
         L".meta{color:#5b6475;font-size:13px}\n"
         L"table{border-collapse:collapse;width:100%;background:#fff;font-size:13px}\n"
         L"th,td{border:1px solid #d9dde4;padding:5px 8px;text-align:left;vertical-align:top}\n"
         L"th{background:#eef1f5}\n"
         L"tr.problem td{background:#fde2e2}tr.generic td{background:#fff3cd}tr.disabled td,tr.notpresent td{color:#7a8190}\n"
         L".sys td:first-child{width:200px;color:#5b6475}\n"
         L"pre{background:#fff;border:1px solid #d9dde4;padding:10px;font-size:12px;overflow:auto;white-space:pre-wrap}\n"
         L".summary{display:inline-block;background:#fff;border:1px solid #d9dde4;padding:8px 12px;margin-top:10px}\n"
         L"</style></head><body>\n";
    r += L"<h1>" + HtmlEscape(std::wstring(T(S::R_Title)) + L" - " + util::ComputerName()) + L"</h1>\n";
    r += L"<div class=\"meta\">" + HtmlEscape(std::wstring(FSB_APP_NAME) + L" " + FSB_APP_VERSION + L" - " + T(S::R_Created) + L": " + util::NowIso()) + L"</div>\n";
    r += L"<div class=\"summary\">" + HtmlEscape(TF(S::R_Summary, (int)devs.size(), pr, ge)) + L"</div>\n";

    r += L"<h2>" + HtmlEscape(T(S::I_Computer)) + L"</h2>\n<table class=\"sys\">\n";
    for (auto& line : util::Split(si.ToText(), L'\n')) {
        std::wstring l = util::Trim(line);
        if (l.size() < 23) continue;
        r += L"<tr><td>" + HtmlEscape(util::Trim(l.substr(0, 22))) + L"</td><td>" + HtmlEscape(util::Trim(l.substr(22))) + L"</td></tr>\n";
    }
    r += L"</table>\n";

    r += L"<h2>" + HtmlEscape(T(S::R_Attention)) + L"</h2>\n";
    bool any = false;
    for (auto& d : devs) {
        if (!d.NeedsAttention()) continue;
        any = true;
        r += L"<pre>" + HtmlEscape(util::ReplaceAll(DeviceDetails(d, sv), L"\r", L"")).substr(0) + L"</pre>\n";
    }
    if (!any) r += L"<p>" + HtmlEscape(T(S::R_None)) + L"</p>\n";

    r += L"<h2>" + HtmlEscape(all ? T(S::R_AllDevices) : T(S::R_Attention)) + L"</h2>\n<table>\n<tr>";
    const S cols[] = { S::C_Name, S::C_Status, S::C_Class, S::C_Identified, S::C_HwId, S::C_DrvProvider, S::C_DrvVersion, S::C_DrvDate };
    for (auto c : cols) r += L"<th>" + HtmlEscape(T(c)) + L"</th>";
    r += L"</tr>\n";
    for (auto& d : devs) {
        if (!all && !d.NeedsAttention()) continue;
        r += L"<tr class=\"" + std::wstring(StateKey(d.state)) + L"\"><td>" + HtmlEscape(d.DisplayName()) + L"</td><td>" +
             HtmlEscape(d.StatusText()) + L"</td><td>" + HtmlEscape(d.className) + L"</td><td>" + HtmlEscape(d.decoded.BestName()) +
             L"</td><td>" + HtmlEscape(d.PrimaryId()) + L"</td><td>" + HtmlEscape(d.driverProvider) + L"</td><td>" +
             HtmlEscape(d.driverVersion) + L"</td><td>" + HtmlEscape(d.driverDate) + L"</td></tr>\n";
    }
    r += L"</table>\n";
    r += L"<p class=\"meta\">pci.ids " + HtmlEscape(g_db.pciInfo.version) + L" - usb.ids " + HtmlEscape(g_db.usbInfo.version) +
         L" - " + HtmlEscape(FSB_APP_URL) + L"</p>\n</body></html>\n";
    return r;
}

} // namespace

ReportFormat ReportFormatFromPath(const std::wstring& path)
{
    if (util::EndsWithI(path, L".csv")) return ReportFormat::Csv;
    if (util::EndsWithI(path, L".txt") || util::EndsWithI(path, L".log")) return ReportFormat::Text;
    return ReportFormat::Html;
}

std::wstring BuildReport(const std::vector<DeviceInfo>& devices, const SystemInfo& si, const std::wstring& supportVendor,
                         ReportFormat fmt, bool includeAll)
{
    switch (fmt) {
    case ReportFormat::Csv: return Csv(devices);
    case ReportFormat::Text: return Text(devices, si, supportVendor, includeAll);
    default: return Html(devices, si, supportVendor, includeAll);
    }
}

bool SaveReport(const std::wstring& path, const std::vector<DeviceInfo>& devices, const SystemInfo& si,
                const std::wstring& supportVendor, bool includeAll)
{
    ReportFormat fmt = ReportFormatFromPath(path);
    std::wstring text = BuildReport(devices, si, supportVendor, fmt, includeAll);
    return util::WriteFileUtf8(path, text, fmt != ReportFormat::Html);
}
