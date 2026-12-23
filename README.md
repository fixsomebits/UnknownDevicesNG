# FixSomeBits UnknownDevicesNG

**Find devices without a (proper) driver, identify them and get to the right driver source quickly.**

UnknownDevicesNG is a small, portable Windows tool for technicians. It is a modern
successor in spirit to the classic freeware *Unknown Devices* by Halfdone Development
(see [Thanks](#thanks-to-the-original-unknown-devices)): it lists the devices of a PC
like the Device Manager, but shows at a glance which devices have no driver, which run on a
Microsoft standard driver (e.g. *Microsoft Basic Display Adapter*), decodes their hardware IDs
and opens the matching online sources: the PC or mainboard manufacturer's support page,
the Microsoft Update Catalog and several ID databases. Installed drivers can be backed up
to install them on another computer.

- Single portable `.exe` (64-bit Windows, x64 or ARM64), no installation, no admin rights required
- Works offline: `pci.ids` and `usb.ids` are embedded and can be updated from within the program
- User interface in 13 European languages (automatic, switchable): Čeština, Dansk, Deutsch, English,
  Español, Français, Italiano, Nederlands, Norsk, Polski, Português, Suomi, Svenska.
  By default the Windows language is used; a language chosen under *View → Language* is remembered
- 64-bit Windows 10 and 11 (Windows 7/8.1 should work as well, but are not tested)

![UnknownDevicesNG main window](docs/screenshots/main_en.png)

*Main window: an HD Audio codec (Realtek ALC897) that only runs on the Microsoft standard driver,
with the decoded IDs in the detail pane. The same window with the German user interface:
[main_de.png](docs/screenshots/main_de.png).*

## Features

### Device list
- **Problem devices** (Device Manager error codes, e.g. code 28 "no driver installed") with an
  explanation of the error code
- **Standard drivers**: graphics adapters on *Microsoft Basic Display Adapter* and HD Audio
  codecs on the Microsoft *High Definition Audio Device* driver
- Filter: *needs attention* / *problem devices only* / *all devices*, optionally including
  disconnected devices
- Columns: device, status, class, identified device, hardware ID, driver provider, version and date
- Detail pane with all hardware and compatible IDs, the decoded IDs and practical hints

### Computer / mainboard identification
- Reads manufacturer, model, serial number / service tag, mainboard and BIOS from SMBIOS
- Detects notebook / desktop / server / virtual machine
- For self-built PCs (placeholder values such as *To Be Filled By O.E.M.*) the mainboard is used
- **Manufacturer support** button:
  - Dell: opens the driver page of the service tag directly
  - Lenovo, HP, Acer: opens the support page and copies the serial number to the clipboard
  - MSI: opens the support page of the mainboard directly (e.g. `msi.com/Motherboard/PRO-B660M-A-DDR4/support`),
    for notebooks the MSI search
  - Gigabyte: opens the manufacturer's search for the model
  - all others: web search for drivers of the model (restricted to the manufacturer's site where known)
  - web search for the mainboard, copy serial number, copy system information
  - templates can be changed or added in `UnknownDevicesNG.ini` (see below)

### Hardware ID decoder
Decodes single IDs, also without a device being present (*Tools > Look up hardware ID*, `Ctrl+L`).
Several IDs can be pasted at once (one per line), e.g. from the Device Manager's *Hardware IDs*.

| Kind | Example | Decoded |
|---|---|---|
| PCI / PCIe | `PCI\VEN_8086&DEV_A0F0&SUBSYS_00748086&REV_20` | vendor, device, board/OEM vendor, subsystem, revision, class code |
| USB | `USB\VID_046D&PID_C52B&MI_00` | vendor, product, interface, device release, USB class |
| HID | `HID\VID_046D&PID_C52B&MI_00&Col01`, `HID\{00001124-...}_VID&0002046d_PID&b015` | USB IDs, HID usage, Bluetooth service and vendor |
| HD Audio | `HDAUDIO\FUNC_01&VEN_10EC&DEV_0256&SUBSYS_17AA22D2` | codec vendor, probable codec (e.g. Realtek ALC256), OEM |
| ACPI | `ACPI\VEN_INT&DEV_33A1`, `ACPI\ELAN0670`, `*PNP0C0A` | vendor prefix, known ACPI/PNP devices, hints (Intel/AMD platform drivers, touchpads, OEM hotkey devices) |
| Monitor | `DISPLAY\DELA0F4` | EDID vendor and product code |
| Storage | `SCSI\DiskNVMe____Samsung_SSD_970_EVO_2B2Q`, `USBSTOR\Disk&Ven_...` | type and product |
| Others | `SWD\...`, `ROOT\...`, `UEFI\RES_{...}`, `SD\...`, `BTHENUM\...` | meaning of the enumerator |
| Short forms | `10EC:8168`, `VEN_8086&DEV_1E3A`, `VID_0BDA&PID_8153` | PCI and USB interpretation |

### Online services
Right-click a device (or use the buttons in the lookup window):

| Service | What it is good for |
|---|---|
| Microsoft Update Catalog | Drivers distributed via Windows Update, searchable by hardware ID (exact ID or vendor + device only) |
| DeviceHunt | PCI/USB vendor and device names |
| PCI ID / USB ID Repository | The source of `pci.ids` / `usb.ids` (incl. subsystem names) |
| Linux Hardware Database | Real-world probes of the device, often with the OEM board/notebook names |
| UEFI PNP/ACPI ID registry | Owner of an ACPI/PNP vendor prefix |
| Web search | `"VEN_xxxx&DEV_yyyy" driver` (search engine configurable) |

**Ask Windows Update** queries the Windows Update Agent for driver updates that are offered
for this PC (nothing is downloaded or installed) and marks the matching devices in the list.
A progress window is shown while the search is running; it can be sent to the background.
Installation is done as usual via *Settings > Windows Update > Advanced options > Optional updates*.

### Driver backup
- *File > Back up driver of selected device* (`Ctrl+B`, also in the context menu) or
  *File > Back up all third-party drivers*
- Copies the complete driver package (INF, CAT, SYS and all other files) from the Windows driver store,
  no administrator rights required
- Creates `UnknownDevicesNG_Drivers_<PC>_<date>` with one folder per driver package plus
  - `DriverInfo.txt`: source computer, provider, version, date and the devices using each package
  - `Install-Drivers.cmd`: installs all packages on the target computer
    (`pnputil /add-driver ... /subdirs /install`, asks for administrator rights, Windows 10 1607 or newer)
- Alternatively, point the Device Manager ("Update driver > Browse my computer") to the backup folder

#### Printer drivers
- **Back up all third-party drivers** includes printer drivers: since Windows Vista, printer drivers are also
  kept in the driver store, no matter whether they were installed by a manufacturer setup, *Add printer* or
  Windows Update. In `DriverInfo.txt` they are listed with the class `Printer`, their folders start with `Printer_`.
- Printer drivers that are part of Windows (e.g. *Microsoft IPP Class Driver*, *Microsoft Print to PDF*) are not
  backed up - they are available on every Windows installation anyway.
- **Back up driver of selected device** only covers the printer driver if the printer itself is selected
  (USB printer, hardware ID `USBPRINT\...`). The print queue (`SWD\PRINTENUM\...`) only uses the generic Windows
  queue driver (`printqueue.inf`). Network printers (TCP/IP) do not appear as devices at all - use
  *Back up all third-party drivers* for them.
- On the target computer, `Install-Drivers.cmd` adds the printer drivers to the driver store. A USB printer is then
  set up automatically when it is connected. For network printers, queue and port are **not** created: add the
  printer as usual (*Add printer*); the backed-up driver is already offered (if necessary, select the backup
  folder via *Have Disk...*).
- Additional software from the manufacturer's setup (status monitor, scan software, toner display, ...) is not
  part of the driver package and is not backed up.
- To move complete printers including queues, ports and settings, use the printer migration (see below).

### Printer migration
UnknownDevicesNG uses the Windows printer migration (`PrintBrm.exe`) to back up and restore complete printers:
print queues, printer ports, printer settings and the printer drivers they use. It complements the driver backup,
which covers the drivers only.

- *Tools > Printer migration > Back up all printers*: creates `UnknownDevicesNG_Printers_<PC>_<date>` with
  - `Printers.printerExport` (the backup)
  - `PrintBrm.log` (output of the printer migration)
  - `Restore-Printers.cmd` (restores the printers on the target computer, asks for administrator rights)
- *Tools > Printer migration > Restore printers*: restores a `.printerExport` file; you choose whether printers,
  ports and drivers that already exist on the computer are overwritten.
- *Tools > Printer migration > Open printer migration wizard*: starts the Windows wizard (`PrintBrmUi.exe`).
- *Back up all third-party drivers* offers to save the printers into the same folder as well. `DriverInfo.txt`
  then contains a section on the printer backup.
- Administrator rights are required (UAC prompt). A progress window is shown while the migration is running.
- The printer migration is part of Windows Pro, Enterprise and Education. It is **not available in Windows Home
  editions** - UnknownDevicesNG shows a note there. Printer drivers can still be saved with the driver backup.

### Reports
*File > Export report* (`Ctrl+S`) writes an HTML report (for customer documentation), a text report
or a CSV table (`;`-separated, UTF-8).

## Command line

```
UnknownDevicesNG.exe                     start the program
UnknownDevicesNG.exe /report <file>      write a report (.html, .txt or .csv)
UnknownDevicesNG.exe /decode <ID> [...]  decode hardware IDs
UnknownDevicesNG.exe /lookup [<ID> ...]  start with the ID lookup window
UnknownDevicesNG.exe /backupdrivers <folder>  back up all third-party drivers
UnknownDevicesNG.exe /backupprinters <folder> back up all printers (printer migration)

Options:
  /all          include devices without problems (report and list)
  /printers     with /backupdrivers: also back up the printers (printer migration)
  /hidden       include disconnected devices
  /lang:xx      language (cs, da, de, en, es, fi, fr, it, nb, nl, pl, pt, sv)
```

Exit code of `/report`: `0` = no problems, `1` = problems or standard drivers found, `2` = error.
Exit code of `/backupdrivers` and `/backupprinters`: `0` = all saved, `1` = some parts failed, `2` = error.

UnknownDevicesNG is a Windows (GUI) program. An interactive command prompt does not wait for it;
use `start /wait` to get the exit code there. Batch files and PowerShell scripts wait:

```bat
start "" /wait UnknownDevicesNG.exe /report C:\Temp\devices.html
echo %ERRORLEVEL%
```

```powershell
$p = Start-Process .\UnknownDevicesNG.exe -ArgumentList '/report','C:\Temp\devices.csv' -Wait -PassThru
$p.ExitCode
```

## Configuration (optional)

Copy `UnknownDevicesNG.ini.example` to `UnknownDevicesNG.ini` next to the program. The language
chosen in the menu is saved in this file as well; if the program folder is not writable, it is saved
in `%LOCALAPPDATA%\UnknownDevicesNG\UnknownDevicesNG.ini` instead.

```ini
[Settings]
Language=auto                                   ; auto or cs, da, de, en, es, fi, fr, it, nb, nl, pl, pt, sv
SearchUrl=https://www.google.com/search?q={Q}   ; web search template

[SupportUrls]
; key = part of the manufacturer name, value = URL template
; placeholders: {SERIAL} {MODEL} {SLUG} {VENDOR} {LOCALE} {LANG}
dell=https://www.dell.com/support/home/{LOCALE}/product-support/servicetag/{SERIAL}/drivers
```

Additional ACPI/PNP IDs can be added in an `acpi.ids` file (see `acpi.ids.example`).

Updated ID databases are saved next to the program if that folder is writable, otherwise in
`%LOCALAPPDATA%\UnknownDevicesNG`. The newest of the embedded and the downloaded versions is used.

## Building

### Visual Studio 2019/2022
```
cmake -B build -A x64        (or -A Win32 for a 32-bit build, not released)
cmake --build build --config Release
```
Or open the folder in Visual Studio ("Open a local folder") and build the CMake target.

### MinGW-w64 (Linux or MSYS2)
```
./build_mingw.sh
```
Creates `out/x64/UnknownDevicesNG.exe` (statically linked). `./build_mingw.sh x86` also builds a 32-bit version in `out/x86/`.

To update the embedded databases before building, replace `data/pci.ids` (https://pci-ids.ucw.cz/v2.2/pci.ids)
and `data/usb.ids` (http://www.linux-usb.org/usb.ids).

## Thanks to the original "Unknown Devices"

UnknownDevicesNG would not exist without **Unknown Devices** by **Halfdone Development**.
For many years this small, free tool was a trusted companion in the toolbox of countless
technicians: start it after a fresh Windows installation, see at a glance what those yellow
question marks in the Device Manager really are, and get to the right driver in no time.
It saved us all a great many hours.

Its last version, 1.4.20, is no longer maintained and was written for Windows versions of its time.
UnknownDevicesNG tries to carry its simple and brilliant idea forward to current Windows versions.

Thank you to Halfdone Development for this wonderful little tool!

UnknownDevicesNG is an independent new implementation and contains no code from the original.

## License

GPL-3.0-or-later with additional terms under section 7 of the GPL:
attribution of the author (7(b)) and marking of modified versions (7(c)).
See [`LICENSE`](LICENSE) and [`NOTICE`](NOTICE) for the exact wording.

The embedded `pci.ids` and `usb.ids` databases are maintained by the PCI ID and USB ID projects
and are distributed under their own licences (see [NOTICE](NOTICE)).

## Disclaimer / Haftungsausschluss

**EN:** This software is provided free of charge as a private, non-commercial
project, **without any warranty**. Use it at your own risk and keep backups.
Liability is limited to intent and gross negligence as far as the law allows;
mandatory statutory liability remains unaffected. Sections 15 to 17 of the GNU GPL v3 apply in addition.

**DE:** Diese Software wird unentgeltlich als privates, nicht-kommerzielles
Projekt bereitgestellt, **ohne Gewähr** für Fehlerfreiheit, Eignung für einen
bestimmten Zweck oder ununterbrochenen Betrieb. Die Nutzung erfolgt auf eigenes
Risiko; legen Sie vor dem Einsatz Datensicherungen an. Der Autor haftet nur für
Vorsatz und grobe Fahrlässigkeit (§§ 521, 523, 524 BGB); zwingende gesetzliche
Haftung bleibt unberührt. Ergänzend gelten die Abschnitte 15 bis 17 der GNU GPL v3.

## Contact

fixsomebits is a private, non-commercial hobby project.
Website: [www.fixsomebits.net](https://www.fixsomebits.net) · E-Mail: [info@fixsomebits.net](mailto:info@fixsomebits.net)

## Changelog

See [CHANGELOG.md](CHANGELOG.md).
