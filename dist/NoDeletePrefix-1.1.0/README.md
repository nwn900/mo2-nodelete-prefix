# NoDelete Prefix for Mod Organizer 2

Adds an **Add [NoDelete] prefix** checkbox to MO2's mod-name installer dialogs:

- **Quick Install** dialog (`installer_quick`)
- **FOMOD Installer** dialog (`installer_fomod`)
- **Manual Install** dialog (`installer_manual`)

Turn the toggle on and the mod name is prefixed with `[NoDelete] ` (tag plus one space) before installation; turn it off and the prefix is removed again.

```
Name  [NoDelete] My Cool Mod
[x] Add [NoDelete] prefix
[ Manual ]              [ OK ] [ Cancel ]
```

## Compatibility

MO2 2.4.4 and 2.5.0+ use incompatible Qt major versions, so the release ships two tiny plugin DLLs and you install the one matching your MO2 version.

| MO2 version | Qt | Plugin file |
| --- | --- | --- |
| 2.4.4 | Qt 5.15 | `NoDeletePrefix-qt5.dll` |
| 2.5.0 and newer (including 2.5.2 and 2.5.3) | Qt 6.5+ | `NoDeletePrefix-qt6.dll` |

Verified live in **MO2 2.4.4**, **MO2 2.5.0**, **MO2 2.5.2**, and **MO2 2.5.3**:

- Quick Install toggle, prefixed name field, and `[NoDelete] NoDelete Smoke Test` installation folder.
- FOMOD Installer toggle, prefixed name field, and `[NoDelete] NoDelete FOMOD Test` installation folder (payload installed from the FOMOD).
- Manual Install toggle, prefixed name field, and `[NoDelete] NoDelete Smoke Test` / `[NoDelete] Plain Smoke Test` installation folders.

MO2 2.5.3 note: as of this writing there is no official 2.5.3 GitHub release; official 2.5.3 betas are Discord dev builds. Live 2.5.3 verification used the public **2.5.3b2-SE1.0.3** portable build from the Senjay Edition GitHub release, which reports `FileVersion 2.5.3` and is based on MO2 2.5.3 Beta 2 revision `cc78137e`. The generic Qt 6 + uibase 2.5.3/master automated tests also pass.

The Qt 6 DLL is compiled against Qt 6.5.0 and MO2 2.5.2's uibase headers. Those headers (`IPlugin`, `VersionInfo`, `PluginSetting`) are unchanged in MO2 2.5.0, 2.5.2, later 2.5.x, and 2.6/master, and the plugin does not call any `IOrganizer` virtual methods, so later MO2 releases stay compatible without rebuilding.

Do **not** copy both DLLs into the same `plugins` folder. Install only the file for your MO2 version.

## Installation

1. Open your MO2 installation folder (the folder containing `ModOrganizer.exe`).
2. Open its `plugins` folder.
3. Copy the matching DLL directly into `plugins`:
   - MO2 2.4.4: `NoDeletePrefix-qt5.dll`
   - MO2 2.5.0 or newer: `NoDeletePrefix-qt6.dll`
4. Start MO2. No settings, ESP, or core changes are needed.

Prebuilt files are in `dist/NoDeletePrefix-1.1.0/`:

- `qt5/NoDeletePrefix-qt5.dll` or `qt6/NoDeletePrefix-qt6.dll`
- `NoDeletePrefix-1.1.0-qt5.zip` and `NoDeletePrefix-1.1.0-qt6.zip` ready-to-share packages

To uninstall, close MO2 and delete the DLL from `plugins`.

## Usage

The toggle appears directly below the **Name** row in all three dialogs.

### Quick Install

1. Start installing a simple archive with the stock Quick Installer, for example **Install Mod...** (`Ctrl+M`) or double-clicking a download in the **Downloads** tab.
2. When the **Quick Install** dialog opens, tick **Add [NoDelete] prefix**.
3. The name field updates immediately, for example `SkyUI 5.2` becomes `[NoDelete] SkyUI 5.2`.
4. Click **OK** (or **Manual**) to install with the prefixed name. Untick the box to remove the prefix again, or click **Cancel** to abort.

### FOMOD Installer

1. Install an archive with a FOMOD installer. The **FOMOD Installer** dialog opens with the toggle under its **Name** field.
2. Tick **Add [NoDelete] prefix**; the name updates immediately.
3. Walk the FOMOD pages and click **Install** (or **Manual**). A checked toggle is honored on the final install and on the Manual path.

### Manual Install

1. Open the Manual Installer, either directly for an unsupported archive or by clicking **Manual** in the Quick Install / FOMOD dialog.
2. The **Install Mods** dialog has the toggle under **Name**, inside the same group box as the content tree.
3. Tick **Add [NoDelete] prefix**; the name updates immediately. Click **OK** to install.

### Behavior details

- The toggle starts unchecked for every dialog.
- The prefix is exactly `[NoDelete] `, case-sensitive, with one space after `]`.
- A name that already starts with `[NoDelete]` is never double-prefixed; a missing or repeated space after an existing tag is normalized to one space.
- Unticking removes the prefix only from the start of the name; a `[NoDelete]` text elsewhere in the name is left alone.
- If you edit the name after ticking the box, the prefix is applied again when you click **OK** / **Install** / **Manual**, so a checked toggle is always honored.
- The toggle resets on the next dialog; it is not persisted.

## Limitations

- The toggle is added only to the stock Quick Install, FOMOD Installer, and Manual Install dialogs listed above. It does not modify the BAIN, Bundle, OMOD, or Wizard installer dialogs.
- If the relevant stock installer plugin is disabled or replaced, or the Quick Installer's `silent` setting skips its dialog, there is no dialog to add the toggle to.
- The plugin changes only the suggested/confirmed mod name. It does not implement deletion protection itself; `[NoDelete]` is a name tag consumed by whatever tools or workflows expect it.

## How it works

`NoDeletePrefixPlugin` implements only `MOBase::IPlugin`. At `init()` it installs a Qt event filter on the application. When a `QDialog` containing the stock installer controls appears, it adds one checkbox directly below the Name row (inside the group box for Manual Install):

- Quick Install: `nameCombo`, `okBtn`, `cancelBtn`, `manualBtn`
- FOMOD Installer: `nameCombo`, `nextBtn`, `prevBtn`, `cancelBtn`, `manualBtn`
- Manual Install: `nameCombo`, `okButton`, `cancelButton`, `treeContent`

Wiring is shared by all three:

- checkbox toggled -> add/remove the prefix in `nameCombo`
- dialog accepted (`QDialog::accepted`) -> ensure the prefix if checked
- Manual button clicked (Quick/FOMOD) -> ensure the prefix if checked

The prefix rules are isolated in `src/modname_prefix.*` as pure functions. Nothing in MO2 or any installer DLL is modified on disk, and the plugin does not use `IOrganizer` methods, which keeps it working across uibase revisions whose `IOrganizer` vtable differs.

## Build from source

Requirements:

- Windows, Visual Studio 2022/2026 C++ toolset, CMake 3.16+
- Qt 5.15.2 MSVC 2019 64-bit (for the Qt 5 / MO2 2.4.4 DLL)
- Qt 6.5.0 MSVC 2019 64-bit (for the Qt 6 / MO2 2.5.0+ DLL; building against 6.5 keeps it loadable in newer Qt 6.7/6.11 runtimes)
- Optional: Qt 6.7.1 for the cross-runtime host test

The matching uibase headers are vendored under `third_party/uibase/2.4.4` and `third_party/uibase/2.5.2`, so no SDK clone is needed.

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build-all.ps1
```

The script builds both DLLs, builds and runs the tests, and stages `dist\NoDeletePrefix-1.1.0`. Override Qt locations if yours differ:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build-all.ps1 `
  -Qt5Prefix 'C:\Qt\5.15.2\msvc2019_64' `
  -Qt6Prefix 'C:\Qt\6.5.0\msvc2019_64' `
  -Qt67Prefix 'C:\Qt\6.7.1\msvc2019_64'
```

Manual build:

```powershell
# Qt 5 / MO2 2.4.4
cmake -S . -B build-qt5 -DBUILD_QT6=OFF -DCMAKE_PREFIX_PATH=C:\Qt\5.15.2\msvc2019_64
cmake --build build-qt5 --config Release

# Qt 6 / MO2 2.5.0+
cmake -S . -B build-qt6 -DBUILD_QT6=ON -DCMAKE_PREFIX_PATH=C:\Qt\6.5.0\msvc2019_64
cmake --build build-qt6 --config Release
```

Useful CMake options:

- `-DBUILD_QT6=OFF|ON` selects the Qt 5 or Qt 6 build.
- `-DMO2_UIBASE_PATH=<path>` overrides the vendored uibase headers (legacy `src/` or newer `include/uibase/` layout is supported).
- `-DUIBASE_IMPORT_LIB=<path>` links a real `uibase.lib` instead of the built-in minimal `VersionInfo` stub.
- `-DNODELETE_BUILD_TESTS=OFF` skips building test executables.

Outputs:

- `build-qt5\Release\NoDeletePrefix-qt5.dll`
- `build-qt6\Release\NoDeletePrefix-qt6.dll`

Both DLLs depend only on their Qt family (`Qt5Widgets`/`Qt5Core` or `Qt6Widgets`/`Qt6Core`) and standard MSVC/UCRT runtime DLLs; `uibase.dll` is not a link-time dependency.

## Tests

```powershell
powershell -ExecutionPolicy Bypass -File scripts\test-all.ps1
```

The automated suite is headless (`QT_QPA_PLATFORM=offscreen`) and covers:

- `nodelete_prefix_tests`: pure prefix rules, idempotence, normalization, removal, and round trips (22 checks).
- `nodelete_dialog_host`: loads the real plugin DLL through `QPluginLoader`, checks `MOBase::IPlugin` metadata/`init()`, and drives three dialogs with the stock class names, layout shapes, and control object names (`SimpleInstallDialog`, `FomodInstallerDialog`, `InstallDialog`). It checks default-off, toggling on/off, existing prefixes, edited names on accept/Manual, placement under the Name row (inside the group box for Manual), Cancel, repeated dialogs, and unrelated dialogs (64 checks).
- The same host built with Qt 6.7.1 loads the Qt 6.5-built plugin DLL, proving forward compatibility across the 2.5.0 -> 2.5.2+ Qt runtime jump.

Live MO2 verification is recorded in `docs/VERIFICATION.md`, with screenshots in `docs/screenshots/`.

## Project layout

| Path | Purpose |
| --- | --- |
| `src/nodelete_prefix_plugin.*` | MO2 plugin, installer dialog watcher, toggle UI and wiring |
| `src/modname_prefix.*` | Pure `[NoDelete] ` prefix add/remove rules |
| `src/version.rc` | Windows DLL version resource |
| `cmake/` | uibase locator, minimal `VersionInfo` linker stub, MSVC/Qt 5 header shim |
| `third_party/uibase/` | LGPL uibase headers for 2.4.4 and 2.5.2 |
| `tests/` | Prefix unit tests and the QPluginLoader dialog host with three fake installer dialogs |
| `scripts/` | One-command build/test scripts |
| `docs/VERIFICATION.md` | Build/test/live-MO2 verification matrix and evidence |

## License

MIT for this plugin; see `LICENSE`. The vendored Mod Organizer uibase headers are LGPL-3.0-or-later; see `third_party/uibase/README.md`.

Mod Organizer 2 is created by Tannin and the MO2 team. This is an independent add-on, not affiliated with the Mod Organizer project.
