# Prism 2.0 Beta 5

This prerelease adds a native transfer dashboard to the Orbit theme. Select a row for its details, open the file location or use the chart to move between transfers. Choose **Table view** or press **F6** to reach the original columns, file priorities and technical details. The complete menu is in the upper-right corner.

[Dashboard](Previews/Dashboard.png) · [Compact cards](Previews/Dashboard-compact.png) · [Narrow window](Previews/Dashboard-narrow.png) · [Empty profile](Previews/Dashboard-empty.png) · [Patch from Beta 4](Beta4-to-Beta5.patch)

## Checks and limitations

The screenshots show the Linux Qt client rendering local synthetic data with the offscreen platform. The largest capture is 2880 × 1800. Windows fonts and borders can differ. The profile in the Windows package starts empty.

The Linux tests covered selection, searching, switching views, density, filtered counts and different window sizes. The existing table and other themes were also checked. The dashboard uses the original desktop model. The qBittorrent engine and WebUI source are unchanged.

The unsigned Windows x64 package passed static dependency checks. Windows startup, live transfers, tray operation and shell integration have not been tested in this build. Use a separate folder and keep your working installation intact.
