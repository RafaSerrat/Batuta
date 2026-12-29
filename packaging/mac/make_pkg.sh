#!/bin/bash
# Batuta Mac installer (.pkg): the Audio Unit, the VST3 and the app, with the licence agreement.
# Used by the cloud build (.github/workflows/build.yml); customers never run this.
# In:  BUILD = the CMake build folder (Batuta_artefacts/Release/{AU,VST3,Standalone})
# Optional (signed and notarized only when set): DEV_ID_APP ("Developer ID Application: …"), DEV_ID_INSTALLER
# ("Developer ID Installer: …"), APPLE_ID, APPLE_TEAM_ID, APPLE_APP_PASSWORD (an app-specific password)
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$HERE/../.."
BUILD="${BUILD:-$ROOT/build-mac}"; VERSION="${VERSION:-$(grep -m1 'project(Batuta VERSION' "$ROOT/CMakeLists.txt" | sed -E 's/.*VERSION ([0-9.]+).*/\1/')}"
ART="$BUILD/Batuta_artefacts/Release"; OUT="${OUT:-$ROOT/dist}"; WORK="$(mktemp -d)"
mkdir -p "$OUT" "$WORK/au/Library/Audio/Plug-Ins/Components" "$WORK/vst3/Library/Audio/Plug-Ins/VST3" "$WORK/app/Applications" "$WORK/res"
cp -R "$ART/AU/Batuta.component" "$WORK/au/Library/Audio/Plug-Ins/Components/"
cp -R "$ART/VST3/Batuta.vst3" "$WORK/vst3/Library/Audio/Plug-Ins/VST3/"
cp -R "$ART/Standalone/Batuta.app" "$WORK/app/Applications/"

if [ -n "${DEV_ID_APP:-}" ]; then   # signed with the hardened runtime, as notarization needs
  for b in "$WORK/au/Library/Audio/Plug-Ins/Components/Batuta.component" "$WORK/vst3/Library/Audio/Plug-Ins/VST3/Batuta.vst3" "$WORK/app/Applications/Batuta.app"; do
    codesign --force --deep --timestamp --options runtime --sign "$DEV_ID_APP" "$b"
  done
else
  for b in "$WORK"/*/Library/Audio/Plug-Ins/*/Batuta.* "$WORK/app/Applications/Batuta.app"; do codesign --force --deep --sign - "$b"; done
fi

# 3 parts, all ticked; the plug-ins go where every DAW looks (Logic Pro, Ableton Live, Cubase…)
pkgbuild --root "$WORK/au"   --identifier com.scoredesignlab.batuta.au   --version "$VERSION" --install-location / "$WORK/au.pkg"
pkgbuild --root "$WORK/vst3" --identifier com.scoredesignlab.batuta.vst3 --version "$VERSION" --install-location / "$WORK/vst3.pkg"
pkgbuild --root "$WORK/app"  --identifier com.scoredesignlab.batuta.app  --version "$VERSION" --install-location / "$WORK/app.pkg"

cp "$HERE/../EULA.txt" "$WORK/res/License.txt"
cat > "$WORK/res/Welcome.txt" <<TXT
Batuta $VERSION by Score Design Lab

This installs Batuta for your DAW (Logic Pro, Ableton Live, Cubase…) as an Audio Unit and a VST3, and the Batuta app.

After installing, open your DAW and add Batuta to a track as an instrument, or open Batuta in Applications.
The first time, Batuta asks for your licence key or starts your free 14-day trial.

Help: support@scoredesignlab.com
TXT
cat > "$WORK/dist.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>Batuta $VERSION</title>
  <organization>com.scoredesignlab</organization>
  <welcome file="Welcome.txt"/>
  <license file="License.txt"/>
  <options customize="allow" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <os-version min="11.0"/>
  <choices-outline>
    <line choice="au"/><line choice="vst3"/><line choice="app"/>
  </choices-outline>
  <choice id="au" title="Audio Unit (Logic Pro, GarageBand…)" start_selected="true"><pkg-ref id="com.scoredesignlab.batuta.au"/></choice>
  <choice id="vst3" title="VST3 (Ableton Live, Cubase, Komplete Kontrol…)" start_selected="true"><pkg-ref id="com.scoredesignlab.batuta.vst3"/></choice>
  <choice id="app" title="Batuta app" start_selected="true"><pkg-ref id="com.scoredesignlab.batuta.app"/></choice>
  <pkg-ref id="com.scoredesignlab.batuta.au">au.pkg</pkg-ref>
  <pkg-ref id="com.scoredesignlab.batuta.vst3">vst3.pkg</pkg-ref>
  <pkg-ref id="com.scoredesignlab.batuta.app">app.pkg</pkg-ref>
</installer-gui-script>
XML
PKG="$OUT/Batuta-$VERSION-Mac.pkg"
if [ -n "${DEV_ID_INSTALLER:-}" ]; then
  productbuild --distribution "$WORK/dist.xml" --resources "$WORK/res" --package-path "$WORK" --sign "$DEV_ID_INSTALLER" "$PKG"
else
  productbuild --distribution "$WORK/dist.xml" --resources "$WORK/res" --package-path "$WORK" "$PKG"
fi
if [ -n "${APPLE_ID:-}" ] && [ -n "${DEV_ID_INSTALLER:-}" ]; then   # Apple checks it, then the ticket goes inside: opens with no warning
  xcrun notarytool submit "$PKG" --apple-id "$APPLE_ID" --team-id "$APPLE_TEAM_ID" --password "$APPLE_APP_PASSWORD" --wait
  xcrun stapler staple "$PKG"
fi
echo "made $PKG"
