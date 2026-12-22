#!/bin/bash
# Usage: make_dmg.sh <artefacts dir> <version>
# Set CODESIGN_IDENTITY to sign with a Developer ID; otherwise the build is ad-hoc signed.
set -euo pipefail
ART="$1"; VERSION="$2"; ID="${CODESIGN_IDENTITY:--}"; ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAGE="$(mktemp -d)"; mkdir -p "$ROOT/dist"
ditto "$ART/Standalone/Guitar Circuit Lab.app" "$STAGE/Guitar Circuit Lab.app"
ditto "$ART/VST3/Guitar Circuit Lab.vst3" "$STAGE/Guitar Circuit Lab.vst3"
cat > "$STAGE/entitlements.plist" <<P
<?xml version="1.0" encoding="UTF-8"?><!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict><key>com.apple.security.device.audio-input</key><true/></dict></plist>
P
OPTS=(--force --sign "$ID"); [ "$ID" != "-" ] && OPTS+=(--timestamp --options runtime)
codesign "${OPTS[@]}" --entitlements "$STAGE/entitlements.plist" "$STAGE/Guitar Circuit Lab.app"
codesign "${OPTS[@]}" "$STAGE/Guitar Circuit Lab.vst3"
codesign --verify --strict "$STAGE/Guitar Circuit Lab.app"; codesign --verify --strict "$STAGE/Guitar Circuit Lab.vst3"
rm "$STAGE/entitlements.plist"
ln -s /Applications "$STAGE/Applications"; ln -s /Library/Audio/Plug-Ins/VST3 "$STAGE/VST3 Plug-Ins"
cat > "$STAGE/Install.txt" <<T
Drag "Guitar Circuit Lab.app" onto Applications.
Drag "Guitar Circuit Lab.vst3" onto VST3 Plug-Ins.
If macOS says the app cannot be checked, open System Settings (or System Preferences),
Privacy and Security, and choose Open Anyway.
T
hdiutil create -volname "Guitar Circuit Lab" -srcfolder "$STAGE" -fs HFS+ -format UDZO -ov "$ROOT/dist/GuitarCircuitLab-$VERSION-macOS-universal.dmg"
