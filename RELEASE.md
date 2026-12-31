# Prism 2.0 Beta 4

This Windows x64 preview introduces two new appearances for the native desktop client. Glacier opens by default with a fresh profile. Orbit uses a deep blue background. Existing theme selections are preserved.

## Desktop changes

- The sidebar, transfer table and inspector sit on separate curved glass surfaces. The background and highlights are painted in Qt. Prism does not capture or blur other windows.
- Both palettes carry through to the toolbar, progress bars, selection states, filters, settings and add dialog.
- The General panel leaves room for the transfer list at high scaling. Drag its divider to adjust the split.

To switch themes, open **View → Appearance (next launch)**. Choose a theme, use **File → Exit** and reopen the application.

[Glacier](Previews/Glacier-selected.png) · [Orbit](Previews/Orbit-selected.png) · [Changes since Beta 3](Beta3-to-Beta4.patch)

## Verification

The 2880 × 1800 screenshots show the running Linux Qt interface at 200% scale with seven local, synthetic transfers. The offscreen tests exercised search, selection, the inspector, preferences and the add dialog. Windows may render fonts and window borders differently.

The Windows build is unsigned. Static checks found no missing imports between bundled binaries. Windows startup, shell integration, tray behavior and live transfers require a Windows test. Keep your working installation and profile separate.

The cumulative patch applies to qBittorrent 5.3.2. Source under src outside the desktop GUI is unchanged.
