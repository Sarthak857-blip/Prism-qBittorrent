# Prism 2.0 beta 1

**Base** qBittorrent 5.3.2 · **Platform** Windows x64 · **Package** unsigned portable ZIP

This first beta brings the transfer overview and selected torrent details into a single workspace. Ctrl+K jumps to a visible transfer. The chart records up to 15 minutes of session speed in memory. Settings search highlights matching controls. Three colour schemes and Classic are available.

## Before testing

Extract to a separate writable folder. Keep the profile directory intact and use a separate download location. To roll back, exit Prism completely and reopen your previous application. See the [Windows guide](PRISM-WINDOWS.txt).

## Verification

One Windows user reported a successful launch and use. Linux offscreen checks covered all four appearances, seven local test transfers, file rechecks, profile restarts, compact navigation, settings search and transfer selection. Static checks found no missing named imports among the 49 bundled Windows binaries.

Broader Windows compatibility, sustained live transfers, tray behaviour, native frame effects and high-DPI layouts still need testing. New labels are in English. Some advanced settings are outside the search index.

The [SHA-256 manifest](SHA256SUMS.txt) lists the original application and corresponding source archives. For example, run this in PowerShell from the download directory and compare the result with the manifest.

```powershell
Get-FileHash -Algorithm SHA256 .\Prism-2.0-Win64.zip
```

[Beta test checklist](TESTING.md) · [Source and build notes](PRISM.md)
