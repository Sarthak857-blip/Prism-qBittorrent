# Prism 2.0 Beta 5 for qBittorrent

**Windows x64 · Native Qt desktop · Independent beta**

Prism gives qBittorrent a compact transfer view, searchable settings and a live speed history. The desktop changes build on [qBittorrent 5.3.2](https://github.com/qbittorrent/qBittorrent/tree/release-5.3.2). The original BitTorrent engine source is unchanged.

![Orbit dashboard](Previews/Dashboard.png)

[Compact cards](Previews/Dashboard-compact.png) · [Small window](Previews/Dashboard-small.png) · [Table view](Previews/Orbit-selected.png) · [Glacier](Previews/Glacier-selected.png)

[Beta 5 changes and validation](RELEASE.md)

## Try the Windows build

[Windows x64 prereleases](https://github.com/Sarthak857-blip/Prism-qBittorrent/releases) · [Build from source](PRISM.md)

Look for **Prism-Beta5-Win64.zip** under Beta 5. This portable build is unsigned and Windows runtime testing is pending. Press **F6** in Orbit to switch between the dashboard and table.

If you have the portable Windows ZIP, follow these steps.

1. Exit qBittorrent and any other Prism instance fully.
2. Extract the entire Windows ZIP to a new writable folder. Keep the included profile folder, DLLs and plugins together.
3. Open **qbittorrent.exe**. Look for **Prism 2.0** in the title bar. The portable profile starts empty.
4. Check the download path before adding data. Use a separate folder for testing so two clients never share a partial download.

[Windows guide and rollback](PRISM-WINDOWS.txt) · [Release notes](RELEASE.md) · [Beta test checklist](TESTING.md)

## Dashboard

Choose a transfer to expand it. Select a progress bar on the right to jump to its transfer. The chart shows up to twelve items in the current sort order. The session panel displays live payload rates and connected peers. Select the chart button there to open Speed.

The dashboard shares the table selection and filters. Press **F6** to switch between them in Orbit. Double-click a row to inspect General or use the three dots in Files to inspect Content. The side panels adapt as the window narrows. The upper-right menu contains the desktop commands.

## Table view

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

Orbit is the default on a new profile. The dashboard is available in Orbit. Glacier, Violet, Azure and Crimson retain their table layouts. Select **View → Appearance (next launch)** and restart using **File → Exit** to switch. Classic restores the standard interface. An external theme overrides this choice.

| Azure | Crimson |
| --- | --- |
| ![Azure transfer view](Previews/Azure-selected.png) | ![Crimson transfer view](Previews/Crimson-selected.png) |

[Quick switcher](Previews/Glacier-jump.png) · [Compact layout](Previews/Glacier-rail.png) · [History](Previews/Glacier-graph.png) · [Settings](Previews/Glacier-options.png) · [Add torrent](Previews/add.png)

Screenshots show the native widgets rendered on Linux with synthetic files. Windows fonts and frame effects may differ.

## Project and licensing

Prism is an independent modification. The qBittorrent project has not endorsed this build. Please report Prism-specific problems here after reviewing [the contribution guide](CONTRIBUTING.md). For sensitive issues see [security reporting](SECURITY.md).

Review the [desktop changes](Prism.patch), [original project documentation](UPSTREAM-README.md), [authors](AUTHORS), [licensing terms](COPYING) and [icon credits](src/gui/prism/LICENSE-Lucide).
