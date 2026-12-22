// SPDX-License-Identifier: GPL-3.0-or-later
// UnknownDevicesNG - user interface languages (English / German here, others in lang_xx.cpp)
// Copyright (c) 2026 Markus Debus
#pragma once
#include "common.h"

// X(id, English, German)
// Strings containing %ls / %d are used as printf format strings.
#define FSB_STRINGS(X) \
    /* --- ID decoding ------------------------------------------------------- */ \
    X(D_Bus,            L"Bus",                                  L"Bus") \
    X(D_Vendor,         L"Vendor",                               L"Hersteller") \
    X(D_Device,         L"Device",                               L"Gerät") \
    X(D_Subsystem,      L"Subsystem",                            L"Subsystem") \
    X(D_SubVendor,      L"Board/OEM vendor",                     L"Platinen-/OEM-Hersteller") \
    X(D_Revision,       L"Revision",                             L"Revision") \
    X(D_Class,          L"Class",                                L"Klasse") \
    X(D_Interface,      L"Interface",                            L"Schnittstelle") \
    X(D_Collection,     L"HID collection",                       L"HID-Collection") \
    X(D_Function,       L"Function",                             L"Funktion") \
    X(D_Codec,          L"Codec",                                L"Codec") \
    X(D_Usage,          L"HID usage",                            L"HID-Verwendung") \
    X(D_Product,        L"Product",                              L"Produkt") \
    X(D_Type,           L"Type",                                 L"Typ") \
    X(D_Service,        L"Bluetooth service",                    L"Bluetooth-Dienst") \
    X(D_AcpiId,         L"ACPI/PNP ID",                          L"ACPI-/PNP-ID") \
    X(D_Instance,       L"Instance part (ignored)",              L"Instanzteil (ignoriert)") \
    X(D_Unknown,        L"unknown (not in database)",            L"unbekannt (nicht in der Datenbank)") \
    X(D_Probable,       L"Probable device",                      L"Vermutliches Gerät") \
    X(D_Hint,           L"Hint",                                 L"Hinweis") \
    X(D_AsPci,          L"Interpreted as PCI vendor/device:",    L"Als PCI-Hersteller/-Gerät gelesen:") \
    X(D_AsUsb,          L"Interpreted as USB vendor/product:",   L"Als USB-Hersteller/-Produkt gelesen:") \
    X(D_Empty,          L"(empty)",                              L"(leer)") \
    X(D_NotRecognized,  L"Format not recognised - the parts are listed individually.", L"Format nicht erkannt - die Bestandteile werden einzeln aufgeführt.") \
    X(D_Interface0,     L"Interface %ls of a composite device",  L"Schnittstelle %ls eines Verbundgeräts") \
    X(D_UsbBcd,         L"Device release %ls",                    L"Geräteversion %ls") \
    X(D_Probably,       L"%ls (probably)",                        L"%ls (vermutlich)") \
    X(D_BtSig,          L"Bluetooth SIG company ID %ls",          L"Bluetooth-SIG-Firmen-ID %ls") \
    X(D_UsbVidNs,       L"USB vendor ID %ls",                     L"USB-Hersteller-ID %ls") \
    X(B_PCI,            L"PCI / PCI Express device (chipset function or expansion card)", L"PCI-/PCI-Express-Gerät (Chipsatzfunktion oder Steckkarte)") \
    X(B_USB,            L"USB device",                           L"USB-Gerät") \
    X(B_HID,            L"Human interface device (keyboard, mouse, touchpad, sensor, ...)", L"Eingabegerät/HID (Tastatur, Maus, Touchpad, Sensor, ...)") \
    X(B_HDAUDIO,        L"High Definition Audio codec (onboard sound, HDMI/DP audio)", L"High-Definition-Audio-Codec (Onboard-Sound, HDMI-/DP-Audio)") \
    X(B_INTELAUDIO,     L"Audio codec on the Intel Smart Sound Technology bus", L"Audio-Codec am Intel-Smart-Sound-Technology-Bus") \
    X(B_ACPI,           L"ACPI device described by the BIOS/UEFI firmware", L"ACPI-Gerät, beschrieben von der BIOS-/UEFI-Firmware") \
    X(B_DISPLAY,        L"Monitor / display panel (identified via EDID)", L"Monitor / Display (Erkennung über EDID)") \
    X(B_BTH,            L"Bluetooth device or service",          L"Bluetooth-Gerät oder -Dienst") \
    X(B_STORAGE,        L"Storage device (SATA/SCSI/NVMe)",      L"Speichergerät (SATA/SCSI/NVMe)") \
    X(B_USBSTOR,        L"USB mass storage device",              L"USB-Massenspeicher") \
    X(B_SWD,            L"Software device created by Windows",   L"Von Windows erzeugtes Software-Gerät") \
    X(B_ROOT,           L"Root-enumerated / virtual device (installed by software)", L"Virtuelles Gerät (von Software installiert)") \
    X(B_UEFI,           L"UEFI firmware resource (BIOS or device firmware)", L"UEFI-Firmware-Ressource (BIOS- oder Geräte-Firmware)") \
    X(B_SD,             L"SD / SDIO device (card reader, onboard WLAN/Bluetooth)", L"SD-/SDIO-Gerät (Kartenleser, Onboard-WLAN/Bluetooth)") \
    X(B_VOLUME,         L"Windows storage volume",               L"Windows-Datenträger/Volume") \
    X(B_GENERIC,        L"Device of the enumerator \"%ls\"",      L"Gerät des Enumerators \"%ls\"") \
    X(B_COMPAT,         L"Generic compatible ID",                L"Allgemeine kompatible ID") \
    X(H_PciOem,         L"The component was built in by %ls - the driver from that manufacturer's support page usually fits best.", L"Die Komponente wurde von %ls verbaut - der Treiber von dessen Supportseite passt meist am besten.") \
    X(H_IntelPlatform,  L"Usually fixed by the Intel chipset, Serial IO, Dynamic Tuning (DPTF) or HID event filter drivers from the notebook/mainboard manufacturer.", L"Meist gelöst durch Intel-Chipsatz-, Serial-IO-, Dynamic-Tuning-(DPTF-) oder HID-Event-Filter-Treiber vom Notebook-/Mainboard-Hersteller.") \
    X(H_AmdPlatform,    L"Usually fixed by the AMD chipset driver (from AMD or the mainboard/notebook manufacturer).", L"Meist gelöst durch den AMD-Chipsatztreiber (von AMD oder vom Mainboard-/Notebook-Hersteller).") \
    X(H_AcpiOem,        L"Vendor-specific notebook function (hotkeys, sensors, energy management) - the driver comes from the manufacturer's support page.", L"Herstellerspezifische Notebook-Funktion (Hotkeys, Sensoren, Energieverwaltung) - Treiber gibt es auf der Supportseite des Herstellers.") \
    X(H_AcpiStd,        L"Standard device with a Windows driver. If it shows a problem: update BIOS/UEFI and the chipset driver.", L"Standardgerät mit Windows-Treiber. Bei Problemen: BIOS/UEFI und Chipsatztreiber aktualisieren.") \
    X(H_Input,          L"Touchpad/touchscreen/pen: driver from the notebook manufacturer or Windows Update. For \"HID over I2C\" devices the Intel/AMD Serial IO (I2C/GPIO) driver must be installed first.", L"Touchpad/Touchscreen/Stift: Treiber vom Notebook-Hersteller oder über Windows Update. Bei \"HID over I2C\"-Geräten muss zuerst der Intel-/AMD-Serial-IO-Treiber (I2C/GPIO) installiert sein.") \
    X(H_RealtekCodec,   L"Probably Realtek %ls - install the audio driver from the PC/mainboard manufacturer (or Realtek).", L"Vermutlich Realtek %ls - Audiotreiber vom PC-/Mainboard-Hersteller (oder von Realtek) installieren.") \
    X(H_HdAudio,        L"Audio codec - install the audio driver from the PC/mainboard manufacturer.", L"Audio-Codec - Audiotreiber vom PC-/Mainboard-Hersteller installieren.") \
    X(H_HdmiAudio,      L"HDMI/DisplayPort audio of the graphics chip - comes with the graphics driver.", L"HDMI-/DisplayPort-Audio des Grafikchips - wird mit dem Grafiktreiber installiert.") \
    X(H_Swd,            L"Created by a Windows component or an application - if it has a problem, repair/reinstall that software.", L"Von einer Windows-Komponente oder Anwendung erzeugt - bei Problemen diese Software reparieren/neu installieren.") \
    X(H_Root,           L"Virtual device of an installed program (VPN, virtualisation, ...) - reinstall that program if it has a problem.", L"Virtuelles Gerät eines installierten Programms (VPN, Virtualisierung, ...) - bei Problemen das Programm neu installieren.") \
    X(H_Uefi,           L"Firmware update slot - updated via Windows Update or the manufacturer's BIOS/firmware update.", L"Firmware-Update-Eintrag - wird über Windows Update oder das BIOS-/Firmware-Update des Herstellers aktualisiert.") \
    X(H_Monitor,        L"Monitor - the generic Windows driver is usually sufficient; a manufacturer INF only adds names/colour profiles.", L"Monitor - der allgemeine Windows-Treiber genügt meist; eine Hersteller-INF ergänzt nur Namen/Farbprofile.") \
    X(H_Gpu,            L"Graphics adapter - install the driver from %ls or from the PC/notebook manufacturer.", L"Grafikkarte/-chip - Treiber von %ls oder vom PC-/Notebook-Hersteller installieren.") \
    X(H_Mei,            L"Intel Management Engine interface - install the Intel Management Engine driver from the PC/mainboard manufacturer.", L"Intel-Management-Engine-Schnittstelle - Intel-Management-Engine-Treiber vom PC-/Mainboard-Hersteller installieren.") \
    X(H_SmBus,          L"SMBus controller - installed by the chipset driver (\"Chipset Device Software\").", L"SMBus-Controller - wird mit dem Chipsatztreiber (\"Chipset Device Software\") installiert.") \
    /* --- device status ---------------------------------------------------- */ \
    X(S_Ok,             L"OK",                                   L"OK") \
    X(S_NoDriver,       L"No driver installed",                  L"Kein Treiber installiert") \
    X(S_Problem,        L"Problem (code %d)",                    L"Problem (Code %d)") \
    X(S_Disabled,       L"Disabled",                             L"Deaktiviert") \
    X(S_NotPresent,     L"Not connected",                        L"Nicht verbunden") \
    X(S_GenericDisplay, L"Microsoft Basic Display driver - no graphics driver from the manufacturer", L"Microsoft-Standardgrafiktreiber - kein Grafiktreiber des Herstellers") \
    X(S_GenericAudio,   L"Microsoft standard HD Audio driver - no codec driver from the manufacturer", L"Microsoft-Standard-HD-Audiotreiber - kein Codec-Treiber des Herstellers") \
    X(S_WuAvailable,    L"driver available via Windows Update",  L"Treiber über Windows Update verfügbar") \
    X(S_UnknownDevice,  L"Unknown device",                       L"Unbekanntes Gerät") \
    /* --- system info -------------------------------------------------------- */ \
    X(I_Computer,       L"Computer",                             L"Computer") \
    X(I_Mainboard,      L"Mainboard",                            L"Mainboard") \
    X(I_Bios,           L"BIOS",                                 L"BIOS") \
    X(I_Serial,         L"S/N",                                  L"S/N") \
    X(I_Os,             L"Windows",                              L"Windows") \
    X(I_Notebook,       L"Notebook",                             L"Notebook") \
    X(I_Desktop,        L"Desktop PC",                           L"Desktop-PC") \
    X(I_Server,         L"Server",                               L"Server") \
    X(I_Tablet,         L"Tablet / convertible",                 L"Tablet / Convertible") \
    X(I_AllInOne,       L"All-in-one PC",                        L"All-in-One-PC") \
    X(I_MiniPc,         L"Mini PC",                              L"Mini-PC") \
    X(I_Virtual,        L"Virtual machine",                      L"Virtuelle Maschine") \
    X(I_Unknown,        L"not reported by the firmware",         L"von der Firmware nicht gemeldet") \
    X(I_SelfBuilt,      L"Mainboard manufacturer is used for support (system data are placeholders)", L"Für den Support wird der Mainboard-Hersteller verwendet (Systemangaben sind Platzhalter)") \
    /* --- main window -------------------------------------------------------- */ \
    X(M_File,           L"&File",                                L"&Datei") \
    X(M_Export,         L"&Export report...\tCtrl+S",            L"Bericht &exportieren...\tStrg+S") \
    X(M_Exit,           L"E&xit",                                L"&Beenden") \
    X(M_View,           L"&View",                                L"&Ansicht") \
    X(M_FilterAttention,L"Devices needing &attention",           L"&Handlungsbedarf (Probleme + Standardtreiber)") \
    X(M_FilterProblems, L"&Problem devices only",                L"Nur &Problemgeräte") \
    X(M_FilterAll,      L"&All devices",                         L"&Alle Geräte") \
    X(M_ShowHidden,     L"Include &disconnected devices",        L"&Nicht verbundene Geräte einbeziehen") \
    X(M_Refresh,        L"&Refresh\tF5",                         L"A&ktualisieren\tF5") \
    X(M_Tools,          L"&Tools",                               L"&Extras") \
    X(M_Lookup,         L"&Look up hardware ID...\tCtrl+L",      L"Hardware-ID &nachschlagen...\tStrg+L") \
    X(M_WuSearch,       L"Ask &Windows Update for drivers",      L"&Windows Update nach Treibern fragen") \
    X(M_WuOpen,         L"Open Windows Update (optional updates)", L"Windows Update öffnen (optionale Updates)") \
    X(M_UpdateDb,       L"&Update ID databases (pci.ids / usb.ids)...", L"ID-&Datenbanken aktualisieren (pci.ids / usb.ids)...") \
    X(M_DevMgr,         L"Open Device &Manager",                 L"&Geräte-Manager öffnen") \
    X(M_Help,           L"&Help",                                L"&Hilfe") \
    X(M_Website,        L"Project &website",                     L"Projekt-&Website") \
    X(M_About,          L"&About UnknownDevicesNG",              L"&Über UnknownDevicesNG") \
    X(M_Language,       L"&Language",                            L"&Sprache") \
    X(M_LangAuto,       L"&Automatic (Windows language)", L"&Automatisch (Windows-Sprache)") \
    X(B_Support,        L"Manufacturer support",          L"Hersteller-Support") \
    X(B_Refresh,        L"Refresh",                              L"Aktualisieren") \
    X(B_Lookup,         L"Look up ID...",                        L"ID nachschlagen...") \
    X(B_WuSearch,       L"Ask Windows Update",                   L"Windows Update fragen") \
    X(B_Export,         L"Export...",                            L"Exportieren...") \
    X(C_Name,           L"Device",                               L"Gerät") \
    X(C_Status,         L"Status",                               L"Status") \
    X(C_Class,          L"Class",                                L"Klasse") \
    X(C_Identified,     L"Identified as",                        L"Erkannt als") \
    X(C_HwId,           L"Hardware ID",                          L"Hardware-ID") \
    X(C_DrvProvider,    L"Driver provider",                      L"Treiberanbieter") \
    X(C_DrvVersion,     L"Driver version",                       L"Treiberversion") \
    X(C_DrvDate,        L"Driver date",                          L"Treiberdatum") \
    X(SB_Counts,        L"%d devices shown - %d problems - %d standard drivers", L"%d Geräte angezeigt - %d Probleme - %d Standardtreiber") \
    X(SB_Db,            L"pci.ids %ls / usb.ids %ls",              L"pci.ids %ls / usb.ids %ls") \
    X(SB_WuRunning,     L"Windows Update is being searched ...", L"Windows Update wird durchsucht ...") \
    X(SB_WuDone,        L"Windows Update: %d driver(s) offered", L"Windows Update: %d Treiber angeboten") \
    X(SB_DbUpdating,    L"Downloading ID databases ...",         L"ID-Datenbanken werden geladen ...") \
    X(SB_Scanning,      L"Scanning devices ...",                 L"Geräte werden erfasst ...") \
    X(DT_Select,        L"Select a device to see the details. Right-click opens online searches.", L"Gerät auswählen, um Details zu sehen. Rechtsklick öffnet die Onlinesuche.") \
    X(DT_InstanceId,    L"Instance ID",                          L"Instanz-ID") \
    X(DT_Status,        L"Status",                               L"Status") \
    X(DT_Driver,        L"Driver",                               L"Treiber") \
    X(DT_DriverNone,    L"(none)",                               L"(keiner)") \
    X(DT_Service,       L"Service",                              L"Dienst") \
    X(DT_Inf,           L"INF",                                  L"INF") \
    X(DT_Location,      L"Location",                             L"Ort") \
    X(DT_HwIds,         L"Hardware IDs (most specific first)",   L"Hardware-IDs (genaueste zuerst)") \
    X(DT_CompatIds,     L"Compatible IDs",                       L"Kompatible IDs") \
    X(DT_Decoded,       L"Decoded",                              L"Entschlüsselt") \
    X(DT_WuOffers,      L"Windows Update offers",                L"Windows Update bietet an") \
    X(DT_Suggestion,    L"Suggestion",                           L"Empfehlung") \
    X(DT_SuggestSupport,L"Look on the support page of %ls (button \"Manufacturer support\") or search the Microsoft Update Catalog (right-click).", L"Auf der Supportseite von %ls nachsehen (Schaltfläche \"Hersteller-Support\") oder im Microsoft Update Catalog suchen (Rechtsklick).") \
    X(DT_SuggestCatalog,L"Search the Microsoft Update Catalog or the manufacturer's website (right-click).", L"Im Microsoft Update Catalog oder auf der Website des Herstellers suchen (Rechtsklick).") \
    /* --- driver backup / busy window -------------------------------------- */ \
    X(M_BackupSelected, L"Back up &driver of selected device...\tCtrl+B", L"&Treiber des ausgewählten Geräts sichern...\tStrg+B") \
    X(M_BackupAll,      L"Back up &all third-party drivers...",  L"&Alle Drittanbieter-Treiber sichern...") \
    X(P_Backup,         L"Back up driver...",                    L"Treiber sichern...") \
    X(G_PickFolder,     L"Select the folder in which the driver backup will be created", L"Ordner wählen, in dem die Treibersicherung angelegt wird") \
    X(G_NoDriver,       L"This device has no installed driver that could be backed up.", L"Für dieses Gerät ist kein Treiber installiert, der gesichert werden könnte.") \
    X(G_InboxAsk,       L"The driver \"%ls\" is part of Windows (inbox driver) and is included in every Windows installation.\n\nBack it up anyway?", L"Der Treiber \"%ls\" ist Bestandteil von Windows (Bordtreiber) und in jeder Windows-Installation enthalten.\n\nTrotzdem sichern?") \
    X(G_BackupDone,     L"Driver backup finished: %d driver package(s) saved, %d failed.\n\nFolder:\n%ls\n\nTo install them on another computer, run Install-Drivers.cmd from that folder (details in DriverInfo.txt).\n\nOpen the folder now?", L"Treibersicherung abgeschlossen: %d Treiberpaket(e) gesichert, %d fehlgeschlagen.\n\nOrdner:\n%ls\n\nZur Installation auf einem anderen Computer dort Install-Drivers.cmd ausführen (Details in DriverInfo.txt).\n\nOrdner jetzt öffnen?") \
    X(G_BackupErrors,   L"Errors:",                              L"Fehler:") \
    X(G_BackupNone,     L"No third-party driver packages were found.", L"Es wurden keine Treiberpakete von Drittanbietern gefunden.") \
    X(G_BackupFailed,   L"The driver could not be backed up:\n%ls", L"Der Treiber konnte nicht gesichert werden:\n%ls") \
    X(G_Busy,           L"Another operation is still running.",  L"Ein anderer Vorgang läuft noch.") \
    X(E_StoreNotFound,  L"driver package not found in the driver store", L"Treiberpaket im Treiberspeicher nicht gefunden") \
    X(E_CopyFailed,     L"copy error %lu: %ls",                  L"Kopierfehler %lu: %ls") \
    X(BW_Title,         L"Please wait",                          L"Bitte warten") \
    X(BW_Wu,            L"Windows Update is being searched for drivers for this computer.\n\nDepending on the connection this takes a few seconds up to a few minutes.", L"Windows Update wird nach Treibern für diesen Computer durchsucht.\n\nJe nach Verbindung dauert das einige Sekunden bis wenige Minuten.") \
    X(BW_Db,            L"The ID databases are being downloaded ...", L"Die ID-Datenbanken werden heruntergeladen ...") \
    X(BW_Collect,       L"Driver packages are being determined ...", L"Treiberpakete werden ermittelt ...") \
    X(BW_Backup,        L"Driver packages are being backed up (%d of %d):\n%ls", L"Treiberpakete werden gesichert (%d von %d):\n%ls") \
    X(BW_Background,    L"Continue in background",               L"Im Hintergrund fortsetzen") \
    X(SB_Backup,        L"Backing up drivers (%d of %d) ...",    L"Treiber werden gesichert (%d von %d) ...") \
    X(DI_Header,        L"Driver backup",                        L"Treibersicherung") \
    X(DI_Created,       L"Created",                              L"Erstellt") \
    X(DI_Source,        L"Source computer",                      L"Quellcomputer") \
    X(DI_Packages,      L"Driver packages (one folder each)",    L"Treiberpakete (je ein Ordner)") \
    X(DI_Inf,           L"INF",                                  L"INF") \
    X(DI_UsedBy,        L"Used by",                              L"Verwendet von") \
    X(DI_NotInUse,      L"(no device connected at backup time)", L"(kein Gerät zum Zeitpunkt der Sicherung verbunden)") \
    X(DI_HowTo,         L"Installation on another computer:\r\n  1. Run Install-Drivers.cmd (asks for administrator rights; Windows 10 1607 or newer)\r\n  2. or Device Manager > device > Update driver > Browse my computer for drivers >\r\n     select this folder with \"Include subfolders\"\r\n  3. or in an administrator prompt: pnputil /add-driver \"<this folder>\\*.inf\" /subdirs /install", L"Installation auf einem anderen Computer:\r\n  1. Install-Drivers.cmd ausführen (fragt nach Administratorrechten; Windows 10 1607 oder neuer)\r\n  2. oder Geräte-Manager > Gerät > Treiber aktualisieren > Auf meinem Computer nach Treibern suchen >\r\n     diesen Ordner mit \"Unterordner einbeziehen\" wählen\r\n  3. oder in einer Administrator-Eingabeaufforderung: pnputil /add-driver \"<dieser Ordner>\\*.inf\" /subdirs /install") \
    X(CL_BackupResult,  L"%d driver package(s) saved to %ls (%d failed)\n", L"%d Treiberpaket(e) gesichert in %ls (%d fehlgeschlagen)\n") \
    /* --- printer migration ------------------------------------------------- */ \
    X(M_PrintMig,       L"&Printer migration",                   L"&Druckermigration") \
    X(M_PmWizard,       L"Open printer migration &wizard (PrintBrmUi)", L"Druckermigrations-&Assistent öffnen (PrintBrmUi)") \
    X(M_PmBackup,       L"&Back up all printers...",             L"Alle Drucker &sichern...") \
    X(M_PmRestore,      L"&Restore printers...",                 L"Drucker &wiederherstellen...") \
    X(G_PmUnavailable,  L"The Windows printer migration (PrintBrm.exe) is not available on this computer.\n\nIt is missing in Windows Home editions. Printer drivers can still be backed up with \"Back up all third-party drivers\"; the printers then have to be added again manually.", L"Die Windows-Druckermigration (PrintBrm.exe) ist auf diesem Computer nicht verfügbar.\n\nSie fehlt in den Home-Editionen von Windows. Druckertreiber lassen sich trotzdem mit \"Alle Drittanbieter-Treiber sichern\" sichern; die Drucker müssen dann von Hand neu hinzugefügt werden.") \
    X(G_PmAskWithDrivers, L"Also back up the printers themselves (queues, ports and settings) into this folder with the Windows printer migration?\n\nAdministrator rights are required.", L"Auch die Drucker selbst (Warteschlangen, Anschlüsse und Einstellungen) mit der Windows-Druckermigration in diesen Ordner sichern?\n\nDafür sind Administratorrechte erforderlich.") \
    X(G_PmOverwrite,    L"Overwrite printers, ports and drivers that already exist on this computer?\n\nYes = overwrite existing objects\nNo = keep existing objects", L"Bereits vorhandene Drucker, Anschlüsse und Treiber auf diesem Computer überschreiben?\n\nJa = vorhandene überschreiben\nNein = vorhandene beibehalten") \
    X(G_PmBackupOk,     L"The printers have been backed up:\n%ls\n\nTo restore them, use Tools > Printer migration > Restore printers or run Restore-Printers.cmd from the same folder.\n\nOpen the folder now?", L"Die Drucker wurden gesichert:\n%ls\n\nZur Wiederherstellung Extras > Druckermigration > Drucker wiederherstellen verwenden oder Restore-Printers.cmd aus demselben Ordner ausführen.\n\nOrdner jetzt öffnen?") \
    X(G_PmRestoreOk,    L"The printers have been restored from:\n%ls\n\nPlease check the printers and print a test page.", L"Die Drucker wurden wiederhergestellt aus:\n%ls\n\nBitte die Drucker prüfen und eine Testseite drucken.") \
    X(G_PmFailed,       L"The printer migration failed (exit code %lu).\n\n%ls\nLog: %ls", L"Die Druckermigration ist fehlgeschlagen (Exitcode %lu).\n\n%ls\nProtokoll: %ls") \
    X(G_PmCancelled,    L"The printer migration was cancelled - administrator rights were not granted.", L"Die Druckermigration wurde abgebrochen - Administratorrechte wurden nicht erteilt.") \
    X(G_PmStartFailed,  L"PrintBrm could not be started (error %lu).", L"PrintBrm konnte nicht gestartet werden (Fehler %lu).") \
    X(G_PmFilter,       L"Printer migration file (*.printerExport)|*.printerExport|", L"Druckermigrationsdatei (*.printerExport)|*.printerExport|") \
    X(G_PmOpenTitle,    L"Select the printer migration file", L"Druckermigrationsdatei auswählen") \
    X(G_PmLineOk,       L"Printers (queues, ports, settings): saved in Printers.printerExport", L"Drucker (Warteschlangen, Anschlüsse, Einstellungen): gesichert in Printers.printerExport") \
    X(G_PmLineFail,     L"Printers (queues, ports, settings): NOT saved - see PrintBrm.log", L"Drucker (Warteschlangen, Anschlüsse, Einstellungen): NICHT gesichert - siehe PrintBrm.log") \
    X(G_PmLineCancel,   L"Printers (queues, ports, settings): not saved - administrator rights were not granted", L"Drucker (Warteschlangen, Anschlüsse, Einstellungen): nicht gesichert - Administratorrechte wurden nicht erteilt") \
    X(BW_PmBackup,      L"The printers are being backed up with the Windows printer migration ...\n\nPlease confirm the request for administrator rights. This can take a few minutes.", L"Die Drucker werden mit der Windows-Druckermigration gesichert ...\n\nBitte die Anfrage nach Administratorrechten bestätigen. Das kann einige Minuten dauern.") \
    X(BW_PmRestore,     L"The printers are being restored with the Windows printer migration ...\n\nPlease confirm the request for administrator rights. This can take a few minutes.", L"Die Drucker werden mit der Windows-Druckermigration wiederhergestellt ...\n\nBitte die Anfrage nach Administratorrechten bestätigen. Das kann einige Minuten dauern.") \
    X(SB_PmRunning,     L"Printer migration running ...",        L"Druckermigration läuft ...") \
    X(DI_Printers,      L"Printers (Windows printer migration)", L"Drucker (Windows-Druckermigration)") \
    X(DI_PrintersHowTo, L"  File:     Printers.printerExport (queues, ports, settings and printer drivers)\r\n  Restore:  run Restore-Printers.cmd (asks for administrator rights; requires PrintBrm.exe,\r\n            which is not available in Windows Home editions)\r\n            or in UnknownDevicesNG: Tools > Printer migration > Restore printers", L"  Datei:    Printers.printerExport (Warteschlangen, Anschlüsse, Einstellungen und Druckertreiber)\r\n  Wiederherstellung: Restore-Printers.cmd ausführen (fragt nach Administratorrechten; benötigt\r\n            PrintBrm.exe, das in Windows-Home-Editionen fehlt)\r\n            oder in UnknownDevicesNG: Extras > Druckermigration > Drucker wiederherstellen") \
    X(CL_PrintersOk,    L"Printers backed up to %ls\n",          L"Drucker gesichert in %ls\n") \
    X(CL_PrintersFail,  L"Printer migration failed (exit code %lu), see %ls\n", L"Druckermigration fehlgeschlagen (Exitcode %lu), siehe %ls\n") \
    /* --- context menus ------------------------------------------------------ */ \
    X(P_Online,         L"Search online",                        L"Online suchen") \
    X(P_CatalogFull,    L"Microsoft Update Catalog (exact ID)",  L"Microsoft Update Catalog (genaue ID)") \
    X(P_CatalogShort,   L"Microsoft Update Catalog (vendor + device only)", L"Microsoft Update Catalog (nur Hersteller + Gerät)") \
    X(P_DeviceHunt,     L"DeviceHunt",                           L"DeviceHunt") \
    X(P_IdRepo,         L"PCI ID / USB ID Repository",           L"PCI-ID- / USB-ID-Repository") \
    X(P_LinuxHw,        L"Linux Hardware Database",              L"Linux Hardware Database") \
    X(P_WebSearch,      L"Web search",                           L"Websuche") \
    X(P_AcpiRegistry,   L"UEFI PNP/ACPI ID registry",            L"UEFI-PNP-/ACPI-ID-Register") \
    X(P_ToLookup,       L"Open in ID lookup window",             L"Im ID-Nachschlagefenster öffnen") \
    X(P_CopyHwId,       L"Copy hardware ID",                     L"Hardware-ID kopieren") \
    X(P_CopyDetails,    L"Copy details",                         L"Details kopieren") \
    X(P_Properties,     L"Device properties",                    L"Geräteeigenschaften") \
    X(P_SupportDirect,  L"Open support page of %ls",              L"Supportseite von %ls öffnen") \
    X(P_SupportSearch,  L"Web search: drivers for %ls",           L"Websuche: Treiber für %ls") \
    X(P_SupportBoard,   L"Web search: drivers for mainboard %ls", L"Websuche: Treiber für Mainboard %ls") \
    X(P_CopySerial,     L"Copy serial number / service tag",     L"Seriennummer / Service-Tag kopieren") \
    X(P_CopySysInfo,    L"Copy system information",              L"Systeminformationen kopieren") \
    X(P_SerialCopied,   L"The serial number %ls has been copied to the clipboard - paste it on the support page.", L"Die Seriennummer %ls wurde in die Zwischenablage kopiert - auf der Supportseite einfügen.") \
    /* --- lookup window ------------------------------------------------------ */ \
    X(L_Title,          L"Look up hardware ID",                  L"Hardware-ID nachschlagen") \
    X(L_Prompt,         L"Hardware ID(s), one per line - e.g. PCI\\VEN_8086&DEV_A0E8&SUBSYS_380717AA, USB\\VID_046D&PID_C52B, ACPI\\INT33A1, 10EC:8168", L"Hardware-ID(s), eine pro Zeile - z. B. PCI\\VEN_8086&DEV_A0E8&SUBSYS_380717AA, USB\\VID_046D&PID_C52B, ACPI\\INT33A1, 10EC:8168") \
    X(L_OnlineFor,      L"Online search for the line with the cursor:", L"Onlinesuche für die Zeile mit dem Cursor:") \
    X(L_Catalog,        L"Update Catalog",                       L"Update Catalog") \
    X(L_IdRepo,         L"ID Repository",                        L"ID-Repository") \
    X(L_Copy,           L"Copy result",                          L"Ergebnis kopieren") \
    X(L_NoOnline,       L"No online lookup is available for this kind of ID.", L"Für diese Art von ID gibt es keine passende Onlinesuche.") \
    /* --- dialogs / messages ------------------------------------------------- */ \
    X(G_ExportFilter,   L"HTML report (*.html)|*.html|Text report (*.txt)|*.txt|CSV table (*.csv)|*.csv|", L"HTML-Bericht (*.html)|*.html|Textbericht (*.txt)|*.txt|CSV-Tabelle (*.csv)|*.csv|") \
    X(G_ExportOk,       L"The report has been saved:\n%ls",       L"Der Bericht wurde gespeichert:\n%ls") \
    X(G_ExportFail,     L"The report could not be saved:\n%ls",   L"Der Bericht konnte nicht gespeichert werden:\n%ls") \
    X(G_DbAsk,          L"The current pci.ids (pci-ids.ucw.cz) and usb.ids (linux-usb.org) (mirror: GitHub) will be downloaded and saved to:\n%ls\n\nContinue?", L"Die aktuellen Dateien pci.ids (pci-ids.ucw.cz) und usb.ids (linux-usb.org) (Spiegel: GitHub) werden heruntergeladen und gespeichert in:\n%ls\n\nFortfahren?") \
    X(G_DbResult,       L"ID database update:\n\npci.ids: %ls\nusb.ids: %ls", L"Aktualisierung der ID-Datenbanken:\n\npci.ids: %ls\nusb.ids: %ls") \
    X(G_DbOk,           L"version %ls saved",                     L"Version %ls gespeichert") \
    X(G_DbFail,         L"failed (%ls)",                          L"fehlgeschlagen (%ls)") \
    X(G_DbInvalid,      L"download invalid",                     L"Download ungültig") \
    X(G_WuFail,         L"Windows Update could not be searched (error 0x%08X).\n\nThe Windows Update service may be disabled or drivers may be excluded by policy.", L"Windows Update konnte nicht durchsucht werden (Fehler 0x%08X).\n\nEventuell ist der Windows-Update-Dienst deaktiviert oder Treiber sind per Richtlinie ausgeschlossen.") \
    X(G_WuResult,       L"Windows Update offers %d driver(s); %d of them match devices on this list.\n\nThe matching devices are marked. Install them via Settings > Windows Update > Advanced options > Optional updates.", L"Windows Update bietet %d Treiber an, davon passen %d zu Geräten dieser Liste.\n\nDie passenden Geräte sind markiert. Installation über Einstellungen > Windows Update > Erweiterte Optionen > Optionale Updates.") \
    X(G_WuNone,         L"Windows Update currently offers no drivers for this computer.", L"Windows Update bietet für diesen Computer derzeit keine Treiber an.") \
    X(G_WuBusy,         L"The Windows Update search is still running.", L"Die Windows-Update-Suche läuft noch.") \
    X(A_Title,          L"About UnknownDevicesNG", L"Info über UnknownDevicesNG") \
    X(A_Desc,           L"Shows devices without a (proper) driver, decodes hardware IDs and leads to the matching driver sources.", L"Zeigt Geräte ohne (passenden) Treiber, entschlüsselt Hardware-IDs und führt zu den passenden Treiberquellen.") \
    X(A_License,        L"Free software under the GNU General Public License v3.0 or later with additional terms (section 7), see LICENSE and NOTICE.\nThis program comes with ABSOLUTELY NO WARRANTY.", L"Freie Software unter der GNU General Public License v3.0 oder neuer mit Zusatzbedingungen (Abschnitt 7), siehe LICENSE und NOTICE.\nDieses Programm wird OHNE JEDE GEWÄHR bereitgestellt.") \
    X(A_Project,        L"Project page:", L"Projektseite:") \
    X(A_Website,        L"Website:", L"Website:") \
    X(A_Contact,        L"Contact:", L"Kontakt:") \
    X(A_Databases,      L"ID databases:", L"ID-Datenbanken:") \
    X(A_AcpiTable,      L"ACPI table: %ls", L"ACPI-Tabelle: %ls") \
    X(G_NoSerial,       L"The firmware does not report a serial number.", L"Die Firmware meldet keine Seriennummer.") \
    /* --- reports ------------------------------------------------------------ */ \
    X(R_Title,          L"Device report",                        L"Gerätebericht") \
    X(R_Created,        L"Created",                              L"Erstellt") \
    X(R_Summary,        L"%d devices - %d with problems - %d with standard drivers", L"%d Geräte - %d mit Problemen - %d mit Standardtreibern") \
    X(R_Attention,      L"Devices needing attention",            L"Geräte mit Handlungsbedarf") \
    X(R_AllDevices,     L"All devices",                          L"Alle Geräte") \
    X(R_None,           L"No devices need attention.",           L"Keine Geräte mit Handlungsbedarf.") \
    /* --- command line ------------------------------------------------------- */ \
    X(CL_Help,          L"UnknownDevicesNG %ls\n\nUsage:\n  UnknownDevicesNG.exe                     start the program\n  UnknownDevicesNG.exe /report <file>      write a report (.html, .txt or .csv)\n  UnknownDevicesNG.exe /decode <ID> [...]  decode hardware IDs\n  UnknownDevicesNG.exe /lookup [<ID> ...]  start with the ID lookup window\n  UnknownDevicesNG.exe /backupdrivers <folder>  back up all third-party drivers\n  UnknownDevicesNG.exe /backupprinters <folder> back up all printers (printer migration)\n\nOptions:\n  /all          include devices without problems (report and list)\n  /printers     with /backupdrivers: also back up the printers (printer migration)\n  /hidden       include disconnected devices\n  /lang:xx      language (cs, da, de, en, es, fi, fr, it, nb, nl, pl, pt, sv)\n\nExit code of /report: 0 = no problems, 1 = problems or standard drivers found, 2 = error\nExit code of /backupdrivers and /backupprinters: 0 = all saved, 1 = some failed, 2 = error\n", L"UnknownDevicesNG %ls\n\nAufruf:\n  UnknownDevicesNG.exe                     Programm starten\n  UnknownDevicesNG.exe /report <Datei>     Bericht schreiben (.html, .txt oder .csv)\n  UnknownDevicesNG.exe /decode <ID> [...]  Hardware-IDs entschlüsseln\n  UnknownDevicesNG.exe /lookup [<ID> ...]  mit dem ID-Nachschlagefenster starten\n  UnknownDevicesNG.exe /backupdrivers <Ordner>  alle Drittanbieter-Treiber sichern\n  UnknownDevicesNG.exe /backupprinters <Ordner> alle Drucker sichern (Druckermigration)\n\nOptionen:\n  /all          auch Geräte ohne Probleme anzeigen (Bericht und Liste)\n  /printers     mit /backupdrivers: auch die Drucker sichern (Druckermigration)\n  /hidden       nicht verbundene Geräte einbeziehen\n  /lang:xx      Sprache (cs, da, de, en, es, fi, fr, it, nb, nl, pl, pt, sv)\n\nExitcode von /report: 0 = keine Probleme, 1 = Probleme oder Standardtreiber gefunden, 2 = Fehler\nExitcode von /backupdrivers und /backupprinters: 0 = alles gesichert, 1 = teilweise fehlgeschlagen, 2 = Fehler\n") \
    X(CL_ReportOk,      L"Report written: %ls (%d problems, %d standard drivers)\n", L"Bericht geschrieben: %ls (%d Probleme, %d Standardtreiber)\n") \
    X(CL_ReportFail,    L"Could not write the report: %ls\n",    L"Bericht konnte nicht geschrieben werden: %ls\n")

enum class S : int {
#define FSB_ENUM(id, en, de) id,
    FSB_STRINGS(FSB_ENUM)
#undef FSB_ENUM
    Count
};

enum class Lang { English = 0, German, French, Spanish, Italian, Dutch, Polish,
                  Portuguese, Czech, Swedish, Danish, Norwegian, Finnish, Count };

struct LangInfo {
    Lang id;
    const wchar_t* code;        // en, de, fr, ...
    const wchar_t* nativeName;  // English, Deutsch, Français, ...
    WORD primaryLangId;         // LANG_ENGLISH, LANG_GERMAN, ...
};
const LangInfo* GetLanguages(int& count);
bool LangFromCode(const std::wstring& code, Lang& out);
const wchar_t* LangCode(Lang l);

void SetLanguage(Lang l);
Lang GetLanguage();
Lang DetectLanguage();       // from the Windows UI language
const wchar_t* T(S id);
std::wstring TF(S id, ...);  // formatted
std::wstring ProblemText(ULONG code);

// translation tables of the additional languages (lang_xx.cpp); missing entries fall back to English
struct LangEntry { S id; const wchar_t* text; };
struct ProblemEntry { ULONG code; const wchar_t* text; };
struct LangTable {
    const LangEntry* strings; size_t stringCount;
    const ProblemEntry* problems; size_t problemCount;
};
extern const LangTable kLangFr, kLangEs, kLangIt, kLangNl, kLangPl,
                       kLangPt, kLangCs, kLangSv, kLangDa, kLangNb, kLangFi;
