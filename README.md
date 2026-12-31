# Prism 2.0 Beta 4 for qBittorrent

**Windows x64 · Native Qt desktop · Independent beta**

Prism gives qBittorrent a compact transfer view, searchable settings and a live speed history. The desktop changes build on [qBittorrent 5.3.2](https://github.com/qbittorrent/qBittorrent/tree/release-5.3.2). The original BitTorrent engine source is unchanged.

![Glacier desktop](Previews/Glacier-selected.png)

[Orbit desktop](Previews/Orbit-selected.png) · [Multiple selections](Previews/Glacier-collection.png)

[Beta 4 changes and validation](RELEASE.md)

## Try the Windows build

This repository contains the [source and build instructions](PRISM.md). Check [Releases](https://github.com/Sarthak857-blip/Prism-qBittorrent/releases) for available Windows packages. The portable preview is unsigned.

If you have the portable Windows ZIP, follow these steps.

1. Exit qBittorrent and any other Prism instance fully.
2. Extract the entire Windows ZIP to a new writable folder. Keep the included profile folder, DLLs and plugins together.
3. Open **qbittorrent.exe**. Look for **Prism 2.0** in the title bar. The portable profile starts empty.
4. Check the download path before adding data. Use a separate folder for testing so two clients never share a partial download.

[Windows guide and rollback](PRISM-WINDOWS.txt) · [Release notes](RELEASE.md) · [Beta test checklist](TESTING.md)

## Find what you need

| Task | Control |
| --- | --- |
| Jump to a visible transfer without changing filters | Press **Ctrl+K**, type a name and press **Enter** |
| See progress, location, speeds and ratio | Select a row and open **General** |
| Inspect technical fields | Choose **All details** in General |
| Inspect speed over time | Open the chart button, select 1, 5 or 15 minutes and hover |
| Find a setting | Open **Options**, press **Ctrl+F** and select a result |
| Compact the sidebar | Click the **Prism** mark |
| Turn off motion | Clear **View → Interface animations** |

## Choose your colour

Glacier is the default on a new profile. Orbit pairs the same layout with deep blue glass. Violet remains available. Select **View → Appearance (next launch)** and restart using **File → Exit** to switch. Classic restores the standard interface. An external theme overrides this choice.

| Azure | Crimson |
| --- | --- |
| ![Azure transfer view](Previews/Azure-selected.png) | ![Crimson transfer view](Previews/Crimson-selected.png) |

[Quick switcher](Previews/Glacier-jump.png) · [Compact layout](Previews/Glacier-rail.png) · [History](Previews/Glacier-graph.png) · [Settings](Previews/Glacier-options.png) · [Add torrent](Previews/add.png)

Screenshots show the native widgets rendered on Linux with synthetic files. Windows fonts and frame effects may differ.

## Project and licensing

Prism is an independent modification. The qBittorrent project has not endorsed this build. Please report Prism-specific problems here after reviewing [the contribution guide](CONTRIBUTING.md). For sensitive issues see [security reporting](SECURITY.md).

Review the [desktop changes](Prism.patch), [original project documentation](UPSTREAM-README.md), [authors](AUTHORS), [licensing terms](COPYING) and [icon credits](src/gui/prism/LICENSE-Lucide).
