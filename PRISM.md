# Prism 2.0 for qBittorrent Desktop

This is an independent, unsigned preview for Windows x64, based on [qBittorrent 5.3.2](https://github.com/qbittorrent/qBittorrent/tree/63f379494f2a95a49a977b235e5f48f06e883877). The complete modified application is in this directory. Read READ-ME.txt in the Windows archive for portable use.

## What changed

Prism uses C++ and Qt Widgets. The application changes are confined to src/gui. The source for the BitTorrent engine, session handling, file operations and WebUI is unchanged. Existing actions and data models continue to handle torrent commands. Dialogs share the palette and control styling while retaining their original workflows. Windows can still draw its own title bar, file picker and other system controls.

### Orbit dashboard

On a new profile the Orbit dashboard opens automatically. F6 toggles between the dashboard and the table. The dashboard uses the same transfer model and selection as the table. The workspace retains its compact mode independently of the table density. Background artwork and icons are drawn locally. The scenic backdrop is part of the application.

### Table features in version 2

- The native toolbar groups priority actions and provides access to the built-in colour choices. The application title identifies Prism 2.0. On Windows, the app requests a native frame suited to the selected palette and the system main-window backdrop where available. Windows retains its snap, minimize and maximize controls. The glass highlights within the client area use Qt painting.
- Click the **Prism** mark for an animated compact sidebar with shared selection. View → Interface animations disables the sidebar transition, selection highlight motion and progress interpolation. These transitions stop when idle.
- The chart button in the transfer overview expands the upload and download history. Choose a 1, 5 or 15 minute window and move the pointer over the graph for sample values. Data is kept only in memory, capped to 15 minutes, and begins at launch.
- **Ctrl+K** searches the current filtered list through a proxy over the transfer model. Selecting a result navigates without opening files or changing the filters. **Ctrl+F** continues to filter the main transfer table.
- Transfer rows include coloured status labels and fractional progress. In General, a new summary shows progress, size, rates, connections, ratio and destination, with fewer summary columns on narrow windows. **All details** reveals the original statistics and metadata. Existing tabs, content control and shortcuts remain.
- Settings adds a navigation sidebar and a Ctrl+F search across page names, labelled checkboxes, groups and simple field captions. Selecting a match opens its page and briefly highlights the target. Dynamically generated table entries and some nested controls are outside this index.
- Add torrent shows the name and the current start mode at the top, with a matching confirmation button. All settings and actions are applied by qBittorrent.
- The new text is in English. Existing upstream translation resources are unchanged. Glacier, Orbit, Violet, Azure, Crimson and Classic are available in View → Appearance (next launch). Use File → Exit and restart to apply. External custom themes take precedence.

## First run

Extract the entire Windows archive to a new writable directory, leave the profile directory in place, exit any running instance and launch qbittorrent.exe. The clean portable profile starts with an empty transfer list. Keep the official installation and its saved state intact. Check the destination for downloaded files. Use a disposable test directory and a small local torrent that you are authorized to share. This is a functional client that can send data and change files.

## Build from the source tree

Review INSTALL and CMakeLists.txt for the upstream build dependencies. For example, use a matching x64 toolchain, Qt 6 with Widgets, private Core headers, SVG and translation tools, Boost, OpenSSL, zlib, libtorrent-rasterbar and CMake with Ninja. Set up the compiler and package search paths before configuring.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

The built-in palettes, icons and stylesheets live under src/gui/prism. Edit each theme in that directory. To regenerate the icon set and optional standalone .qbtheme packages, install Node.js, Python 3 and Qt 6 rcc, place rcc on PATH, then run `npm ci` and `python theme.py`. This preserves the native stylesheets, palettes and the hand-tinted Glacier and Orbit icons. Build the application to use all desktop features.

Prism.patch is provided separately for review against the unmodified release-5.3.2 tree. In a clean copy of that release, run `git apply --check /path/to/Prism.patch` and then `git apply /path/to/Prism.patch`. Skip this step in the included source, which already has the changes. The upstream project asks human contributors to review, take responsibility for and submit their own changes. This preview has not been submitted or approved.

## Build details and verification

The Windows executable was cross-compiled on Linux with MinGW-w64 GCC 14, UCRT, MSYS2 Qt 6.12.1 and libtorrent-rasterbar 2.1.3. The build-support directory contains the separate cross-build setup, a package manifest and the static check. The native build commands above are the standard alternative for maintainers.

The packaging check compares application source files outside src/gui byte for byte against the release, checks that the patch applies, and verifies ZIP integrity. The PE check examines x64 architecture and named imports between bundled binaries. It cannot validate Windows system components or dynamic plugin initialization. SHA256SUMS.txt in the Windows archive covers the executable and packaged DLLs.

The same UI code ran under Linux with Qt 6.8.2 and libtorrent 2.0.11 using the offscreen platform. The Previews directory contains captures of the actual desktop widgets from isolated test profiles. Seven private trackerless torrents were generated locally with synthetic byte patterns. Local rechecks covered zero, partial and full completion. The tests reopened the profiles, switched layouts, selected a transfer with Jump, inspected details and speed history, and navigated settings. The add dialog was also opened separately and its start checkbox toggled. No sample transfers, real files or user profiles are shipped. The Linux test harness is excluded from the Windows executable.

The portable preview includes a separate empty profile. Windows application binaries in this build differ from Prism 1. A successful v1 launch does not validate v2. Windows startup, network transfers, the tray, desktop integration and updates still require validation. Visuals can vary with system fonts, DPI and window decoration.

### Checks before regular use or contribution

- Launch on a clean Windows x64 machine with the portable profile. Verify the application version, legal notice and first-run defaults.
- Verify high DPI, keyboard navigation, narrow windows, long names and right-to-left text. Test appearance changes after a complete exit.
- Add a local test torrent stopped. Select rows and test filters, categories, tags, search, sorting, details, preferences, menu shortcuts and the compact sidebar.
- Test a permitted transfer in an isolated folder. Verify start, stop, recheck, queue order, speed limits, restart and resume. Confirm file and tracker details agree with the original client.
- Check tray behaviour, file associations and update prompts on Windows. Avoid replacing an existing installation during these tests.

## Licensing

See COPYING, COPYING.GPLv2, COPYING.GPLv3 and AUTHORS. Prism's application changes use the upstream source terms, including the OpenSSL linking exception. See src/gui/prism/LICENSE-Lucide for Lucide and Feather icon credits. The Windows bundle includes third-party notices in Licenses.
