#!/bin/bash
# Installiert VST3 + App fuer den aktuellen Benutzer und entfernt die Download-Quarantaene.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
VST="$HERE/NAM Player.vst3"; APP="$HERE/NAM Player.app"
[ -d "$VST" ] || VST="$HERE/../build-mac/NamPlayer_artefacts/Release/VST3/NAM Player.vst3"
[ -d "$APP" ] || APP="$HERE/../build-mac/NamPlayer_artefacts/Release/Standalone/NAM Player.app"
mkdir -p "$HOME/Library/Audio/Plug-Ins/VST3" "$HOME/Applications"
rm -rf "$HOME/Library/Audio/Plug-Ins/VST3/NAM Player.vst3" "$HOME/Applications/NAM Player.app"
cp -R "$VST" "$HOME/Library/Audio/Plug-Ins/VST3/"
cp -R "$APP" "$HOME/Applications/"
xattr -dr com.apple.quarantine "$HOME/Library/Audio/Plug-Ins/VST3/NAM Player.vst3" 2>/dev/null || true
xattr -dr com.apple.quarantine "$HOME/Applications/NAM Player.app" 2>/dev/null || true
echo "Installiert:"
echo "  ~/Library/Audio/Plug-Ins/VST3/NAM Player.vst3"
echo "  ~/Applications/NAM Player.app"
