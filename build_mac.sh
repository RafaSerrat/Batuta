#!/bin/bash
# Builds Batuta 1.86.2 and installs them for your DAW (Logic Pro, Ableton Live, Cubase…) (Audio Units, VST3) and as an app.
#   1. Quit your DAW (Logic Pro, Ableton Live, Cubase…).
#   2. Open Terminal and paste:   cd ~/Documents/Batuta-1.86.2 && bash build_mac.sh
# If the first Batuta preview is still in Documents or Downloads, its JUCE copy is
# reused (a few minutes). Otherwise JUCE is downloaded first (10 to 20 minutes).
set -euo pipefail
cd "$(dirname "$0")"

JUCE_TAG="9.0.4"
CMAKE_VERSION="3.30.5"
say() { printf "\n\033[1;36m==> %s\033[0m\n" "$1"; }

# --- tools -----------------------------------------------------------------------
if ! xcode-select -p >/dev/null 2>&1; then
  say "Installing Apple's command line tools (a window will open). Run this script again when it finishes."
  xcode-select --install || true
  exit 1
fi
mkdir -p third_party
# reuse what the first preview already downloaded
for old in "$HOME/Documents/Batuta-1.15/third_party" "$HOME/Documents/Batuta-1.14/third_party" "$HOME/Documents/Batuta-1.13/third_party" "$HOME/Documents/Synthfonia-1.3/third_party" "$HOME/Documents/Batuta-1.12/third_party" "$HOME/Documents/Batuta-1.11/third_party" "$HOME/Documents/Synthfonia-1.2/third_party" "$HOME/Documents/Batuta-1.10/third_party" "$HOME/Documents/Synthfonia-1.1/third_party" "$HOME/Documents/Batuta-1.9.9/third_party" "$HOME/Documents/Synthfonia-0.9.1/third_party" "$HOME/Documents/Batuta-1.9.8/third_party" "$HOME/Documents/Synthfonia-0.9/third_party" "$HOME/Documents/Batuta-1.9.7/third_party" "$HOME/Documents/Synthfonia-0.8/third_party" "$HOME/Documents/Batuta-1.9.6/third_party" "$HOME/Documents/Batuta-1.9.5/third_party" "$HOME/Documents/Batuta-1.9.4/third_party" "$HOME/Documents/Batuta-1.9.3/third_party" "$HOME/Documents/Batuta-1.9.2/third_party" "$HOME/Documents/Batuta-1.9.1/third_party" "$HOME/Documents/Batuta-1.9/third_party" "$HOME/Documents/Batuta-1.8/third_party" "$HOME/Documents/Batuta-1.7/third_party" "$HOME/Documents/Batuta-1.9/third_party" "$HOME/Documents/Batuta-1.5/third_party" "$HOME/Documents/Batuta-1.4.11/third_party" "$HOME/Documents/Batuta-1.4.10/third_party" "$HOME/Documents/Batuta-1.4.9/third_party" "$HOME/Documents/Batuta-1.4.8/third_party" "$HOME/Documents/Batuta-1.4.7/third_party" "$HOME/Documents/Batuta-1.4.6/third_party" "$HOME/Documents/Batuta-1.4.5/third_party" "$HOME/Documents/Batuta-1.4.4/third_party" "$HOME/Documents/Batuta-1.4.3/third_party" "$HOME/Documents/Batuta-1.4.2/third_party" "$HOME/Documents/Batuta-1.4.1/third_party" "$HOME/Documents/Batuta-1.4/third_party" "$HOME/Documents/Batuta-1.3/third_party" "$HOME/Documents/Batuta-1.2/third_party" "$HOME/Documents/Batuta-1.1/third_party" "$HOME/Documents/Batuta-1.0.2/third_party" "$HOME/Documents/Batuta-1.0.1/third_party" "$HOME/Documents/Batuta-1.0/third_party" "$HOME/Documents/Batuta-0.9/third_party" "$HOME/Documents/Batuta-0.8/third_party" "$HOME/Documents/Batuta-0.7/third_party" "$HOME/Documents/Batuta-0.6.2/third_party" "$HOME/Documents/Batuta-0.6.1/third_party" "$HOME/Documents/Batuta-0.6/third_party" "$HOME/Documents/Batuta-0.5/third_party" "$HOME/Documents/Batuta-0.4/third_party" "$HOME/Documents/Batuta-0.3/third_party" "$HOME/Documents/Batuta-0.2/third_party" "$HOME/Documents/BatutaPreview/Batuta/third_party" "$HOME/Downloads/BatutaPreview/Batuta/third_party"; do
  if [ ! -e third_party/JUCE ] && [ -d "$old/JUCE" ]; then say "Reusing JUCE from the earlier Batuta"; ln -s "$(cd "$old/JUCE" && pwd -P)" third_party/JUCE; fi
  if [ ! -e third_party/cmake ] && [ -d "$old/cmake" ]; then ln -s "$(cd "$old/cmake" && pwd -P)" third_party/cmake; fi
done
if command -v cmake >/dev/null 2>&1; then
  CMAKE="cmake"
else
  CMAKE="$PWD/third_party/cmake/CMake.app/Contents/bin/cmake"
  if [ ! -x "$CMAKE" ]; then
    say "Downloading CMake $CMAKE_VERSION"
    curl -L --fail -o third_party/cmake.tgz \
      "https://github.com/Kitware/CMake/releases/download/v${CMAKE_VERSION}/cmake-${CMAKE_VERSION}-macos-universal.tar.gz"
    tar -xzf third_party/cmake.tgz -C third_party
    mv "third_party/cmake-${CMAKE_VERSION}-macos-universal" third_party/cmake
    rm third_party/cmake.tgz
  fi
fi
if [ ! -e third_party/JUCE ]; then
  say "Downloading JUCE $JUCE_TAG"
  git clone --depth 1 --branch "$JUCE_TAG" https://github.com/juce-framework/JUCE.git third_party/JUCE
fi

# --- build -----------------------------------------------------------------------
say "Building Batuta 1.86.2 for this Mac"
FREE_GB=$(df -g . | awk 'NR==2 {print $4}')
if [ "${FREE_GB:-0}" -lt 3 ]; then
  echo "Only ${FREE_GB} GB free on this Mac. The build needs about 3 GB. Free some space, then run this again."
  exit 1
fi
"$CMAKE" -S . -B build-mac \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES="$(uname -m)" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
  -DJUCE_DIR="$PWD/third_party/JUCE"
"$CMAKE" --build build-mac --config Release -j "$(sysctl -n hw.ncpu)"

say "Checking the arranging engine and the timing"
./build-mac/coretests | tail -1 || echo "(an engine check failed; Batuta is installed anyway, tell me what it says)"
./build-mac/playertests | tail -1 || echo "(a timing check failed; Batuta is installed anyway, tell me what it says)"

# --- install ---------------------------------------------------------------------
COMP="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$COMP"
install_bundle() {
  local name; name="$(basename "$1")"
  rm -rf "$COMP/$name"
  cp -R "$1" "$COMP/"
  codesign --force --deep --sign - "$COMP/$name" >/dev/null 2>&1 || true
  echo "  installed $name"
}
say "Installing"
install_bundle "build-mac/Batuta_artefacts/Release/AU/Batuta.component"
# 1.71.2: Batuta Link is no longer part of Batuta: older copies are removed
rm -rf "$COMP/Batuta Link.component" >/dev/null 2>&1 || true
# Batuta as VST3 too, for Komplete Kontrol (its browser and knobs)
VST3DIR="$HOME/Library/Audio/Plug-Ins/VST3"
mkdir -p "$VST3DIR"
if [ -d "build-mac/Batuta_artefacts/Release/VST3/Batuta.vst3" ]; then
  rm -rf "$VST3DIR/Batuta.vst3"
  cp -R "build-mac/Batuta_artefacts/Release/VST3/Batuta.vst3" "$VST3DIR/"
  codesign --force --deep --sign - "$VST3DIR/Batuta.vst3" >/dev/null 2>&1 || true
  echo "  installed Batuta.vst3 (for Ableton Live, Cubase, Studio One, Reaper, Bitwig, FL Studio... and Komplete Kontrol)"
fi
rm -rf "$VST3DIR/Batuta Link.vst3" >/dev/null 2>&1 || true
# 1.11: Batuta on its own (no Logic needed): the instruments you load inside Batuta play your keyboard
APPS="/Applications"; [ -w "$APPS" ] || { APPS="$HOME/Applications"; mkdir -p "$APPS"; }
if [ -d "build-mac/Batuta_artefacts/Release/Standalone/Batuta.app" ]; then
  rm -rf "$APPS/Batuta.app"
  cp -R "build-mac/Batuta_artefacts/Release/Standalone/Batuta.app" "$APPS/"
  codesign --force --deep --sign - "$APPS/Batuta.app" >/dev/null 2>&1 || true
  touch "$APPS/Batuta.app"   # 1.14: the Dock shows its new icon (1.15: and macOS forgets the old one)
  /System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister -f "$APPS/Batuta.app" >/dev/null 2>&1 || true
  killall Dock >/dev/null 2>&1 || true
  echo "  installed Batuta.app in $APPS (Batuta on its own)"
fi
mkdir -p "$HOME/Music/Batuta/Articulation Maps"
rm -f "$HOME/Library/Caches/AudioUnitCache/com.apple.audiounits.cache" >/dev/null 2>&1 || true   # 1.45: the new maker name (Score Design Lab) shows at once
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true

say "Checking the Audio Units"
ok=1
auval -v aumu Bta1 Btut >/tmp/batuta_auval.txt 2>&1 || ok=0
if [ "$ok" = 1 ]; then
  echo "Batuta's Audio Unit passed Apple's validation."
else
  echo "The Audio Unit reported a problem. Send me this file:"
  echo "  /tmp/batuta_auval.txt"
fi

cat <<'DONE'

Done. Batuta 1.86.2 is installed, for every DAW (Audio Unit and VST3) and as an app.
  In your DAW:  Batuta is under Score Design Lab (like Synthfonia). Put it on an instrument track, then load
                your instruments inside Batuta (Backstage).
                Batuta's song menu > Set up your DAW has the steps for yours.
  On its own:   open Batuta in Applications (Options > Audio/MIDI Settings: your keyboard and speakers).
DONE
