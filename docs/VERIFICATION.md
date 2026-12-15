# Verification record

Date: 2026-12-14
Plugin version: 1.1.0 (Quick Install + FOMOD Installer + Manual Install toggles)
Host: Windows, MSVC 19.51.36260.0 (Visual Studio 18 BuildTools), CMake 4.4.4
Qt used: 5.15.2 (MO2 2.4.4), 6.5.0 (MO2 2.5.0+ plugin build), 6.7.1 (cross-runtime host and master-uibase compile check)

## Build matrix

| Build | Qt | uibase headers | Result |
| --- | --- | --- | --- |
| `build-qt5` | 5.15.2 | `third_party/uibase/2.4.4` | plugin + tests built, 0 errors/warnings |
| `build-qt6` | 6.5.0 | `third_party/uibase/2.5.2` | plugin + tests built, 0 errors/warnings |
| `build-qt6-host-67` | 6.7.1 | `third_party/uibase/2.5.2` | test host built; loads the Qt 6.5-built plugin |
| `build-qt6-master` | 6.7.1 | uibase `master` (`include/uibase/` layout) | plugin + tests built and passed |

`dumpbin /dependents` for both shipped DLLs:

```
NoDeletePrefix-qt5.dll:
  Qt5Widgets.dll, Qt5Core.dll, VCRUNTIME140_1.dll, VCRUNTIME140.dll,
  api-ms-win-crt-string-l1-1-0.dll, api-ms-win-crt-heap-l1-1-0.dll,
  api-ms-win-crt-runtime-l1-1-0.dll, KERNEL32.dll

NoDeletePrefix-qt6.dll:
  Qt6Widgets.dll, Qt6Core.dll, VCRUNTIME140_1.dll, VCRUNTIME140.dll,
  api-ms-win-crt-string-l1-1-0.dll, api-ms-win-crt-heap-l1-1-0.dll,
  api-ms-win-crt-runtime-l1-1-0.dll, KERNEL32.dll
```

Exports: `qt_plugin_instance` and `qt_plugin_query_metadata` (Qt 5) /
`qt_plugin_query_metadata_v2` (Qt 6). Neither DLL links against `uibase.dll`;
MO2 supplies the host Qt and plugin interfaces at runtime. Both report
`FileVersion 1.1.0.0`.

## Automated tests (`scripts\build-all.ps1` -> `scripts\test-all.ps1`)

Actual output, all headless with `QT_QPA_PLATFORM=offscreen`:

```
== Qt 5 prefix unit tests ==
22 checks, 0 failures
== Qt 5 plugin host test ==
64 checks, 0 failures
== Qt 6.5 prefix unit tests ==
22 checks, 0 failures
== Qt 6.5 plugin host test ==
64 checks, 0 failures
== Qt 6.7 host loading the Qt 6.5-built plugin ==
64 checks, 0 failures
```

Master-uibase build (Qt 6.7.1 runtime, uibase `master`):

```
22 checks, 0 failures   (prefix unit tests)
64 checks, 0 failures   (dialog host)
```

`nodelete_dialog_host` loads the actual compiled plugin DLL with
`QPluginLoader`, checks `MOBase::IPlugin` casting/`name()`/`description()`/
`init(nullptr)`, and drives three dialogs with the stock class names, layout
shapes, and control object names:

- `SimpleInstallDialog` (Quick Install): default off, toggle on/off, edited name
  on OK, pre-existing prefix not duplicated, Manual path, Cancel, repeated
  dialogs, unrelated dialog.
- `FomodInstallerDialog` (FOMOD): toggle present below the Name row, default
  off, toggle on/off, edited name prefixed on Install, Manual path honors
  checked toggle.
- `InstallDialog` (Manual): toggle present inside the group box between the Name
  row and the content tree, default off, toggle on/off, edited name prefixed on
  OK.

## Live MO2 tests

Each test used an isolated portable instance copy, only the matching plugin DLL
in `plugins\`, a clean `mods\` folder, and test archives:

- `NoDelete Smoke Test.zip` / `Plain Smoke Test.zip`: simple archive
  (`meshes\nodelete_smoke_marker.txt`) for Quick Install and Manual Install.
- `NoDelete FOMOD Test.zip`: `fomod/ModuleConfig.xml` + `fomod/info.xml` with
  info Name `NoDelete FOMOD Test` and payload `meshes\fomod_marker.txt`.

Installs were driven through MO2's own **Install Mod...** (`Ctrl+M`) and the
corresponding dialog.

| MO2 | Plugin DLL | Dialog | Action | Installed folder | Result |
| --- | --- | --- | --- | --- | --- |
| 2.4.4 | `NoDeletePrefix-qt5.dll` | FOMOD Installer | tick, Install | `[NoDelete] NoDelete FOMOD Test` | pass |
| 2.4.4 | `NoDeletePrefix-qt5.dll` | Manual Install (via Quick Manual) | tick, OK | `[NoDelete] NoDelete Smoke Test` | pass |
| 2.5.0 | `NoDeletePrefix-qt6.dll` | FOMOD Installer | tick, Install | `[NoDelete] NoDelete FOMOD Test` | pass |
| 2.5.0 | `NoDeletePrefix-qt6.dll` | Manual Install (via Quick Manual) | tick, OK | `[NoDelete] NoDelete Smoke Test` | pass |
| 2.5.2 | `NoDeletePrefix-qt6.dll` | FOMOD Installer | tick, Install | `[NoDelete] NoDelete FOMOD Test` | pass |
| 2.5.2 | `NoDeletePrefix-qt6.dll` | Manual Install (via Quick Manual) | tick, OK | `[NoDelete] NoDelete Smoke Test` | pass |
| 2.5.3 | `NoDeletePrefix-qt6.dll` | Quick Install | tick, OK | `[NoDelete] NoDelete Smoke Test` | pass |
| 2.5.3 | `NoDeletePrefix-qt6.dll` | FOMOD Installer | tick, Install | `[NoDelete] NoDelete FOMOD Test` | pass |
| 2.5.3 | `NoDeletePrefix-qt6.dll` | Manual Install (via Quick Manual) | tick, OK | `[NoDelete] Plain Smoke Test` | pass |

Quick Install was also verified live on 2.4.4, 2.5.0 and 2.5.2 in version 1.0.0
and is covered by the shared host tests and the 2.5.3 live Quick run in 1.1.0;
the Quick dialog toggle was visibly present on 2.4.4/2.5.0/2.5.2 while opening
the Manual Install path above. All three dialogs use the same toggle/wiring code
in 1.1.0.

The 2.5.2 FOMOD payload and the 2.5.2 Manual/Quick payloads were found on disk
under the respective prefixed `mods\...` folders; the 2.4.4, 2.5.0 and 2.5.3
mod folders matched their `installing to` log lines.

### MO2 2.5.3 build used

Official MO2 2.5.3 is currently a Discord dev-build beta with no GitHub release
tag/asset. The public **Mod Organizer 2 Senjay Edition 2.5.3b2-SE1.0.3**
portable archive was downloaded from its GitHub release
(`Senjay-id/modorganizer2-senjay`, tag `2.5.3b2-SE1.0.3`, asset
`Mod.Organizer.2.Senjay.Edition.2.5.3b2-SE1.0.3-portable.archive.zip`). It
reports `FileVersion 2.5.3`, starts as `Mod Organizer version 2.5.3 revision
cc78137e` (based on MO2 2.5.3 Beta 2), and shows
`Mod Organizer v2.5.3b2-SE1.0.3 (nwn9*)` in the title bar. It uses uibase
2.5.3 and Qt 6.7.3. This is the public 2.5.3 build tested live here.

Relevant MO2 log lines (`logs\mo_interface.log`):

```
-- MO2 2.4.4 (Qt 5 DLL) --
[2026-12-14 22:05:07.274 I] starting Mod Organizer version 2.4.4 revision 14c6aef ...
[2026-12-14 22:05:08.044 D] loaded plugin 'NoDelete Prefix' from 'NoDeletePrefix-qt5.dll' - [Plugin]
[2026-12-14 22:06:19.952 D] installing to "...\Mod.Organizer-2.4.4\mods\[NoDelete] NoDelete FOMOD Test"
[2026-12-14 22:07:46.518 D] installing to "...\Mod.Organizer-2.4.4\mods\[NoDelete] NoDelete Smoke Test"

-- MO2 2.5.0 (Qt 6 DLL) --
[2026-12-14 22:08:10.481 I] starting Mod Organizer version 2.5.0 revision 22714e5c ...
[2026-12-14 22:08:11.580 D] loaded plugin 'NoDelete Prefix' from 'NoDeletePrefix-qt6.dll' - [Plugin]
[2026-12-14 22:08:50.473 D] installing to "...\Mod.Organizer-2.5.0\mods\[NoDelete] NoDelete FOMOD Test"
[2026-12-14 22:10:54.272 D] installing to "...\Mod.Organizer-2.5.0\mods\[NoDelete] NoDelete Smoke Test"

-- MO2 2.5.2 (Qt 6 DLL) --
[2026-12-14 21:55:59.009 I] starting Mod Organizer version 2.5.2 revision 9c130cbf ...
[2026-12-14 21:55:59.804 D] loaded plugin 'NoDelete Prefix' from 'NoDeletePrefix-qt6.dll' - [Plugin]
[2026-12-14 21:57:55.068 D] installing to "...\Mod.Organizer-2.5.2\mods\[NoDelete] NoDelete FOMOD Test"
[2026-12-14 21:59:27.693 D] installing to "...\Mod.Organizer-2.5.2\mods\[NoDelete] NoDelete Smoke Test"

-- MO2 2.5.3 (2.5.3b2-SE1.0.3, Qt 6 DLL) --
[2026-12-14 22:00:01.090 I] starting Mod Organizer version 2.5.3 revision cc78137e ...
[2026-12-14 22:00:02.041 D] loaded plugin 'NoDelete Prefix@1.1.0.0' from 'NoDeletePrefix-qt6.dll' - [Plugin]
[2026-12-14 22:01:27.181 D] installing to "...\Mod.Organizer-2.5.3\mods\[NoDelete] NoDelete Smoke Test"
[2026-12-14 22:02:12.085 D] installing to "...\Mod.Organizer-2.5.3\mods\[NoDelete] NoDelete FOMOD Test"
[2026-12-14 22:04:30.759 D] installing to "...\Mod.Organizer-2.5.3\mods\[NoDelete] Plain Smoke Test"
```

Visual evidence (cropped full-resolution desktop screenshots):

- Quick Install: `screenshots/mo2-2.5.2-quick-install-off.png`,
  `mo2-2.5.2-quick-install-on.png`, `mo2-2.5.3-quick-install-on.png`
- FOMOD Installer: `screenshots/mo2-2.4.4-fomod-on.png`,
  `mo2-2.5.2-fomod-on.png`, `mo2-2.5.3-fomod-on.png`
- Manual Install: `screenshots/mo2-2.4.4-manual-on.png`,
  `mo2-2.5.2-manual-on.png`, `mo2-2.5.3-manual-on.png`

## Compatibility rationale

- **MO2 2.4.4** uses Qt 5.15. The Qt 5 DLL is compiled against the 2.4.4 uibase
  headers and verified live.
- **MO2 2.5.0 and newer** use Qt 6. The Qt 6 DLL is compiled against Qt 6.5.0
  and uibase 2.5.2 headers. `IPlugin`, `VersionInfo`, and `PluginSetting` are
  identical in uibase `v2.5.0` (`e1b3012`), `v2.5.2`, `v2.5.3-beta.2.1`,
  `v2.6.0-dev.5`, and `master` (verified with `git diff`), and the plugin calls
  no `IOrganizer` virtual methods, so it does not depend on the per-release
  `IOrganizer` vtable layout.
- The same Qt 6.5-built DLL was loaded by MO2 2.5.0 (Qt 6.5), MO2 2.5.2
  (Qt 6.7.1), MO2 2.5.3 (Qt 6.7.3), and the Qt 6.7.1 host test.
- The plugin compiles and passes its tests against current uibase `master`
  headers (new `include/uibase/` layout).
- The stock installer control object names used for detection and placement are
  unchanged across MO2 2.4.4, 2.5.0, and 2.5.2+:
  - Quick Install: `nameCombo`, `okBtn`, `cancelBtn`, `manualBtn`
  - FOMOD Installer: `nameCombo`, `nextBtn`, `prevBtn`, `cancelBtn`, `manualBtn`
  - Manual Install: `nameCombo`, `okButton`, `cancelButton`, `treeContent`

## Shipped artifact hashes

Under `dist\NoDeletePrefix-1.1.0\`:

```
qt5\NoDeletePrefix-qt5.dll            35328 bytes  DE175ED97A991D5DAA64176794C6FF983883AB2D4353C6610F40EF2A0D72EB31
qt6\NoDeletePrefix-qt6.dll            36864 bytes  16C482A5A05EAFD3D2530DB6392EE76E3472B7B45F08AFB6746B1918944136BC
NoDeletePrefix-1.1.0-qt5.zip          18513 bytes  D813FE7B08365F057EAAFFAB86E6132A9F89A1F08DA857CCC10757A424556458
NoDeletePrefix-1.1.0-qt6.zip          19223 bytes  CCE1F575A1100177E03E75E8390735D9B6B15E8947C254F1A6C128BFC7C31AD1
```

If `README.md` or `LICENSE` or source changes, re-run `scripts\build-all.ps1`
to refresh the staged copies, DLLs, and ZIP packages.
