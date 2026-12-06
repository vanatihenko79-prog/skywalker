#!/bin/bash
# Double-click to install Skywalker for the current user (VST3 + AU) and remove Gatekeeper quarantine.
cd "$(dirname "$0")"
VST3="$HOME/Library/Audio/Plug-Ins/VST3"
AU="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3" "$AU"
rm -rf "$VST3/Skywalker.vst3" "$AU/Skywalker.component"
cp -R Skywalker.vst3 "$VST3/"
cp -R Skywalker.component "$AU/"
xattr -dr com.apple.quarantine "$VST3/Skywalker.vst3" "$AU/Skywalker.component" Skywalker.app 2>/dev/null
killall -9 AudioComponentRegistrar 2>/dev/null
echo ""
echo "Skywalker installed:"
echo "  $VST3/Skywalker.vst3"
echo "  $AU/Skywalker.component"
echo "Rescan plugins in your DAW. Done."
