#!/usr/bin/env bash
set -Eeuo pipefail
mkdir -p "$HOME/Downloads/logs"
log="$HOME/Downloads/logs/labelforge-install-$(date +%Y%m%d-%H%M%S).log"
exec > >(awk '{ print strftime("[%Y-%m-%d %H:%M:%S]"), $0; fflush() }' | tee -a "$log") 2>&1
trap 'rc=$?; echo "Installer exit status: $rc; log: $log"' EXIT
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
if [[ ${1:-} != --no-deps ]]; then
  if command -v dnf >/dev/null; then
    sudo dnf install -y gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtwayland qt6-qtsvg cups-client zint
  elif command -v pacman >/dev/null; then
    sudo pacman -S --needed --noconfirm gcc cmake ninja qt6-base qt6-wayland qt6-svg cups zint
  elif command -v apt-get >/dev/null; then
    sudo apt-get install -y g++ cmake ninja-build qt6-base-dev qt6-wayland libqt6svg6 cups-client zint
  else
    echo 'Unsupported distro. Install Qt 6 Widgets/PrintSupport development packages, Qt Wayland, CMake, Ninja, C++ compiler, CUPS client, Zint CLI; rerun with --no-deps.'; exit 1
  fi
fi
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
cmake --install build
# Quote the per-user binary path for desktop-entry argument parsing.
bin_path="$HOME/.local/bin/labelforge"
entry="$HOME/.local/share/applications/labelforge.desktop"
tmp="$(mktemp "${entry}.XXXXXX")"
escaped="${bin_path//\\/\\\\}"
escaped="${escaped//\"/\\\"}"
escaped="${escaped//%/%%}"
printf '%s\n' '[Desktop Entry]' 'Type=Application' 'Name=LabelForge' 'Comment=Design and print labels' "Exec=env QT_QPA_PLATFORM=wayland \"$escaped\"" 'Icon=labelforge' 'Terminal=false' 'Categories=Graphics;' > "$tmp"
chmod 644 "$tmp"
mv -f -- "$tmp" "$entry"
printf '\nInstalled. Open LabelForge from your application menu.\nRun manually: QT_QPA_PLATFORM=wayland "%s/.local/bin/labelforge"\nLog: %s\n' "$HOME" "$log"
