#!/usr/bin/env bash
#
# Double-click this file to install the ctrlDelay build sitting next to it.
#
# Anything downloaded from the internet gets flagged by macOS as untrusted, and
# Ableton will silently refuse to load a flagged plugin. This script clears that
# flag and copies the plugin into place, so there is nothing to do by hand.

set -euo pipefail

cd "$(dirname "$0")"

VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"

echo "Clearing the macOS download flag ..."
xattr -dr com.apple.quarantine ctrlDelay.vst3 ctrlDelay.component ctrlDelay.app 2>/dev/null || true

echo "Installing ..."
mkdir -p "$VST3_DIR" "$AU_DIR"
rm -rf "$VST3_DIR/ctrlDelay.vst3" "$AU_DIR/ctrlDelay.component"
cp -R ctrlDelay.vst3      "$VST3_DIR/"
cp -R ctrlDelay.component "$AU_DIR/"

echo
echo "Done."
echo "  VST3        $VST3_DIR/ctrlDelay.vst3"
echo "  Audio Unit  $AU_DIR/ctrlDelay.component"
echo
echo "Restart Ableton, or hit Rescan in Preferences > Plug-Ins."
echo "To see the interface without opening Ableton, double-click ctrlDelay.app."
echo
read -r -p "Press Return to close."
