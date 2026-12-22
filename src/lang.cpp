// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - user interface languages (English / German)
// Copyright (c) 2026 Markus Debus
#include "lang.h"
#include <cstdarg>

namespace {

const wchar_t* const kEn[] = {
#define FSB_EN(id, en, de) en,
    FSB_STRINGS(FSB_EN)
#undef FSB_EN
};

const wchar_t* const kDe[] = {
#define FSB_DE(id, en, de) de,
    FSB_STRINGS(FSB_DE)
#undef FSB_DE
};

static_assert(sizeof(kEn) / sizeof(kEn[0]) == (size_t)S::Count, "string table size");

Lang g_lang = Lang::English;
const wchar_t* g_table[(size_t)S::Count];     // active strings (other languages, English fallback)
const LangTable* g_extra = nullptr;

// sorted by the native name (order of the Language menu)
const LangInfo kLanguages[] = {
    { Lang::Czech,      L"cs", L"\u010Ce\u0161tina", LANG_CZECH },
    { Lang::Danish,     L"da", L"Dansk",      LANG_DANISH },
    { Lang::German,     L"de", L"Deutsch",    LANG_GERMAN },
    { Lang::English,    L"en", L"English",    LANG_ENGLISH },
    { Lang::Spanish,    L"es", L"Espa\u00F1ol", LANG_SPANISH },
    { Lang::French,     L"fr", L"Fran\u00E7ais", LANG_FRENCH },
    { Lang::Italian,    L"it", L"Italiano",   LANG_ITALIAN },
    { Lang::Dutch,      L"nl", L"Nederlands", LANG_DUTCH },
    { Lang::Norwegian,  L"nb", L"Norsk",      LANG_NORWEGIAN },
    { Lang::Polish,     L"pl", L"Polski",     LANG_POLISH },
    { Lang::Portuguese, L"pt", L"Portugu\u00EAs", LANG_PORTUGUESE },
    { Lang::Finnish,    L"fi", L"Suomi",      LANG_FINNISH },
    { Lang::Swedish,    L"sv", L"Svenska",    LANG_SWEDISH },
};

const LangTable* ExtraTable(Lang l)
{
    switch (l) {
    case Lang::French: return &kLangFr;
    case Lang::Spanish: return &kLangEs;
    case Lang::Italian: return &kLangIt;
    case Lang::Dutch: return &kLangNl;
    case Lang::Polish: return &kLangPl;
    case Lang::Portuguese: return &kLangPt;
    case Lang::Czech: return &kLangCs;
    case Lang::Swedish: return &kLangSv;
    case Lang::Danish: return &kLangDa;
    case Lang::Norwegian: return &kLangNb;
    case Lang::Finnish: return &kLangFi;
    default: return nullptr;
    }
}

struct Problem { ULONG code; const wchar_t* en; const wchar_t* de; };

// Device Manager problem codes (CM_PROB_*)
const Problem kProblems[] = {
    { 1,  L"The device is not configured correctly.", L"Das Gerät ist nicht richtig konfiguriert." },
    { 3,  L"The driver may be corrupted, or the system is low on memory.", L"Der Treiber ist eventuell beschädigt oder der Arbeitsspeicher reicht nicht aus." },
    { 9,  L"The firmware reports invalid information for this device.", L"Die Firmware meldet ungültige Angaben zu diesem Gerät." },
    { 10, L"The device cannot start.", L"Das Gerät kann nicht gestartet werden." },
    { 12, L"Not enough free resources for this device.", L"Für dieses Gerät sind nicht genügend freie Ressourcen vorhanden." },
    { 14, L"The computer must be restarted for this device to work.", L"Der Computer muss neu gestartet werden, damit das Gerät funktioniert." },
    { 16, L"Windows cannot identify all resources this device uses.", L"Windows kann nicht alle Ressourcen dieses Geräts ermitteln." },
    { 18, L"The drivers for this device must be reinstalled.", L"Die Treiber für dieses Gerät müssen neu installiert werden." },
    { 19, L"Configuration information in the registry is incomplete or damaged.", L"Die Konfigurationsdaten in der Registrierung sind unvollständig oder beschädigt." },
    { 21, L"Windows is removing this device.", L"Windows entfernt dieses Gerät." },
    { 22, L"The device is disabled.", L"Das Gerät ist deaktiviert." },
    { 24, L"The device is not present, not working properly, or has no drivers installed.", L"Das Gerät ist nicht vorhanden, funktioniert nicht richtig oder es sind keine Treiber installiert." },
    { 28, L"No driver is installed for this device.", L"Für dieses Gerät ist kein Treiber installiert." },
    { 29, L"The device is disabled by the firmware (BIOS/UEFI).", L"Das Gerät wurde von der Firmware (BIOS/UEFI) deaktiviert." },
    { 31, L"Windows cannot load the drivers required for this device.", L"Windows kann die für das Gerät erforderlichen Treiber nicht laden." },
    { 32, L"The driver service for this device is disabled.", L"Der Treiberdienst für dieses Gerät ist deaktiviert." },
    { 33, L"Windows cannot determine which resources are required.", L"Windows kann nicht ermitteln, welche Ressourcen benötigt werden." },
    { 34, L"The device requires manual configuration.", L"Das Gerät muss manuell konfiguriert werden." },
    { 35, L"The firmware (BIOS/UEFI) lacks information for this device - a firmware update may help.", L"Der Firmware (BIOS/UEFI) fehlen Angaben zu diesem Gerät - ein Firmware-Update kann helfen." },
    { 36, L"Interrupt translation failed (IRQ configuration).", L"IRQ-Zuordnung fehlgeschlagen." },
    { 37, L"The driver returned a failure when it was started.", L"Der Treiber hat beim Start einen Fehler gemeldet." },
    { 38, L"A previous instance of the driver is still in memory.", L"Eine vorherige Instanz des Treibers ist noch geladen." },
    { 39, L"The driver may be corrupted or missing.", L"Der Treiber ist eventuell beschädigt oder fehlt." },
    { 40, L"The driver's service key in the registry is missing or damaged.", L"Der Dienstschlüssel des Treibers in der Registrierung fehlt oder ist beschädigt." },
    { 41, L"The driver was loaded but cannot find the hardware.", L"Der Treiber wurde geladen, findet aber die Hardware nicht." },
    { 42, L"A duplicate device is already running in the system.", L"Ein doppeltes Gerät läuft bereits im System." },
    { 43, L"The device reported a problem and was stopped.", L"Das Gerät hat ein Problem gemeldet und wurde angehalten." },
    { 44, L"An application or service has shut down this device.", L"Eine Anwendung oder ein Dienst hat das Gerät heruntergefahren." },
    { 45, L"The device is currently not connected.", L"Das Gerät ist zurzeit nicht angeschlossen." },
    { 46, L"Windows is shutting down - the device is not available.", L"Windows wird heruntergefahren - das Gerät ist nicht verfügbar." },
    { 47, L"The device was prepared for safe removal.", L"Das Gerät wurde zum sicheren Entfernen vorbereitet." },
    { 48, L"The driver was blocked because of known problems.", L"Der Treiber wurde wegen bekannter Probleme blockiert." },
    { 49, L"The system registry is too large.", L"Die Systemregistrierung ist zu groß." },
    { 50, L"Windows cannot apply all properties of this device.", L"Windows kann nicht alle Eigenschaften dieses Geräts übernehmen." },
    { 51, L"The device is waiting for another device to start.", L"Das Gerät wartet auf den Start eines anderen Geräts." },
    { 52, L"The digital signature of the driver cannot be verified.", L"Die digitale Signatur des Treibers kann nicht überprüft werden." },
    { 53, L"The device is reserved for the Windows kernel debugger.", L"Das Gerät ist für den Windows-Kerneldebugger reserviert." },
    { 54, L"The device failed and is being reset.", L"Das Gerät ist ausgefallen und wird zurückgesetzt." },
    { 56, L"Windows is still setting up the class configuration of this device.", L"Windows richtet die Klassenkonfiguration dieses Geräts noch ein." },
};

} // namespace

const LangInfo* GetLanguages(int& count)
{
    count = (int)(sizeof(kLanguages) / sizeof(kLanguages[0]));
    return kLanguages;
}

bool LangFromCode(const std::wstring& code, Lang& out)
{
    if (util::EqualsI(code, L"no") || util::EqualsI(code, L"nn")) { out = Lang::Norwegian; return true; }
    for (const auto& l : kLanguages)
        if (util::EqualsI(code, l.code)) { out = l.id; return true; }
    return false;
}

const wchar_t* LangCode(Lang l)
{
    for (const auto& x : kLanguages) if (x.id == l) return x.code;
    return L"en";
}

void SetLanguage(Lang l)
{
    g_lang = l;
    g_extra = ExtraTable(l);
    for (size_t i = 0; i < (size_t)S::Count; ++i) g_table[i] = kEn[i];
    if (g_extra)
        for (size_t i = 0; i < g_extra->stringCount; ++i) {
            size_t idx = (size_t)g_extra->strings[i].id;
            if (idx < (size_t)S::Count && g_extra->strings[i].text) g_table[idx] = g_extra->strings[i].text;
        }
}

Lang GetLanguage() { return g_lang; }

Lang DetectLanguage()
{
    WORD primary = PRIMARYLANGID(GetUserDefaultUILanguage());
    for (const auto& l : kLanguages)
        if (l.primaryLangId == primary) return l.id;
    return Lang::English;
}

const wchar_t* T(S id)
{
    int i = (int)id;
    if (i < 0 || i >= (int)S::Count) return L"";
    if (g_lang == Lang::German) return kDe[i];
    if (g_lang == Lang::English || !g_table[i]) return kEn[i];
    return g_table[i];
}

std::wstring TF(S id, ...)
{
    wchar_t buf[4096];
    va_list ap;
    va_start(ap, id);
    int n = _vsnwprintf(buf, 4095, T(id), ap);
    va_end(ap);
    if (n < 0) n = 4095;
    buf[n] = 0;
    return buf;
}

std::wstring ProblemText(ULONG code)
{
    if (g_extra)
        for (size_t i = 0; i < g_extra->problemCount; ++i)
            if (g_extra->problems[i].code == code) return g_extra->problems[i].text;
    for (const auto& p : kProblems)
        if (p.code == code) return g_lang == Lang::German ? p.de : p.en;
    return TF(S::S_Problem, (int)code);
}
