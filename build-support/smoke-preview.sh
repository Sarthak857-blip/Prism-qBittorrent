#!/usr/bin/env bash
# For the Linux build with probe.cpp linked by build-support/CMakeLists.txt.
# This script uses only synthetic test fixtures in a fresh temporary profile.
set -eu
source_dir="$(cd "$(dirname "$0")" && pwd)"
app="$(realpath "${1:?Pass the path of the Linux offscreen probe executable}")"
test_root="$(mktemp -d)"
cd "$test_root"
export HOME="$test_root/home"
export XDG_CONFIG_HOME="$HOME/.config" XDG_DATA_HOME="$HOME/.local/share" QT_QPA_PLATFORM=offscreen
export PRISM_ISOLATED_TEST=1
python3 "$source_dir/fixtures.py"
printf 'Results will be written in %s\n' "$test_root"
for style in Glacier Orbit Violet Azure Crimson Classic; do
    base="$test_root/$style"
    mkdir -p "$base/qBittorrent/config"
    cat >"$base/qBittorrent/config/qBittorrent.conf" <<CONF
[Preferences]
General\\Locale=en
General\\NoSplashScreen=true
[Appearance]
Prism=$style
[LegalNotice]
Accepted=true
[BitTorrent]
Session\\DHTEnabled=false
Session\\PeXEnabled=false
Session\\LSDEnabled=false
Session\\Interface=lo
Session\\DefaultSavePath=$test_root/showcase/files
[Network]
PortForwardingEnabled=false
CONF
    (
        cd "$base"
        PRISM_FIXTURE_RECHECK=1 timeout 50 "$app" --profile="$base" --add-stopped=true --skip-dialog=true "$test_root"/showcase/*.torrent >first.log 2>&1
        if [ "$style" = Orbit ]; then
            sed -i 's/^PrismDashboard=false/PrismDashboard=true/' qBittorrent/config/qBittorrent.conf
        fi
        timeout 50 "$app" --profile="$base" >resume.log 2>&1
        grep -F 'Table rows 7' resume.log
        test -s selected.png
        if [ "$style" = Orbit ]; then
            test -s studio.png
            test -s dense.png
            grep -F "Completed filter 2" resume.log
            grep -F "Studio search 1" resume.log
            grep -F "Clear search 7" resume.log
            grep -F "Returned to table true" resume.log
            grep -F "Reopened dashboard true" resume.log
        fi
        if [ "$style" != Classic ]; then
            grep -F "Summary true" resume.log
            grep -F "Summary hidden true" resume.log
            grep -F "Saved density true" resume.log
            grep -F "Empty search 0" resume.log
            grep -F 'Scope "All" 7' resume.log
            grep -F 'Jump matches 1' resume.log
            grep -F 'Orion reference library.tar' resume.log |grep -F 'Jump selection'
            test -s graph.png
            test -s jump.png
        fi
    )
done
