#!/usr/bin/env bash
# Draws the wallpapers of the distribution (wallpaper.cpp) in distro/rootfs.
#   scripts/dev.sh exec distro/tools/wallpaper.sh
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
g++ -O2 -std=c++20 -fPIC wallpaper.cpp $(pkg-config --cflags --libs Qt6Gui) -o /tmp/wallpaper
/tmp/wallpaper ../rootfs/usr/share/wallpapers/PlasmaCenter/contents 3840 2160
