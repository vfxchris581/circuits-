#!/bin/bash
# Usage: make_dmg.sh <artefacts dir> <version>
# Set CODESIGN_IDENTITY to sign with a Developer ID; otherwise the build is ad-hoc signed.
set -euo pipefail
ART="$1"; VERSION="$2"; ID="${CODESIGN_IDENTITY:--}"; ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAGE="$(mktemp -d)"; mkdir -p "$ROOT/dist"
ditto "$ART/Standalone/Circuit.app" "$STAGE/Circuit.app"
ditto "$ART/VST3/Circuit.vst3" "$STAGE/Circuit.vst3"
# The icon JUCE makes holds only two sizes; this one has them all.
cp "$ROOT/app/icon/Icon.icns" "$STAGE/Circuit.app/Contents/Resources/Icon.icns"
cat > "$STAGE/entitlements.plist" <<P
<?xml version="1.0" encoding="UTF-8"?><!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict><key>com.apple.security.device.audio-input</key><true/></dict></plist>
P
OPTS=(--force --sign "$ID"); [ "$ID" != "-" ] && OPTS+=(--timestamp --options runtime)
codesign "${OPTS[@]}" --entitlements "$STAGE/entitlements.plist" "$STAGE/Circuit.app"
codesign "${OPTS[@]}" "$STAGE/Circuit.vst3"
codesign --verify --strict "$STAGE/Circuit.app"; codesign --verify --strict "$STAGE/Circuit.vst3"
rm "$STAGE/entitlements.plist"
cp "$ROOT/docs/Circuit-Manual.pdf" "$STAGE/Circuit Manual.pdf"
ln -s /Applications "$STAGE/Applications"; ln -s /Library/Audio/Plug-Ins/VST3 "$STAGE/VST3 Plug-Ins"
cat > "$STAGE/Install.txt" <<T
Drag "Circuit.app" onto Applications.
Drag "Circuit.vst3" onto VST3 Plug-Ins.
If you had version 0.4.0 or older, delete "Guitar Circuit Lab.app" and "Guitar Circuit Lab.vst3"
from the same two folders first. Your projects and settings are kept.
If macOS says the app cannot be checked, open System Settings (or System Preferences),
Privacy and Security, and choose Open Anyway.
Circuit Manual.pdf explains everything else. In the app, press F1 to open it.
T
hdiutil create -volname "Circuit" -srcfolder "$STAGE" -fs HFS+ -format UDZO -ov "$ROOT/dist/Circuit-$VERSION-macOS-universal.dmg"
