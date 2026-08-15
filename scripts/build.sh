#!/usr/bin/env bash
#
# Builds ctrlDelay and installs it where Ableton will find it.
#
#   ./scripts/build.sh            release build, installs, opens the standalone app
#   ./scripts/build.sh --debug    debug build (compiles faster, runs slower)
#   ./scripts/build.sh --clean    throw away the build folder and start over
#   ./scripts/build.sh --no-open  build and install, but do not open the app
#
# The first run downloads JUCE and takes a few minutes. Every run after that is
# fast, because only the files you changed get recompiled.

set -euo pipefail

cd "$(dirname "$0")/.."

BUILD_TYPE="Release"
BUILD_DIR="build"
OPEN_APP=1

for arg in "$@"; do
    case "$arg" in
        --debug)   BUILD_TYPE="Debug"; BUILD_DIR="build-debug" ;;
        --clean)   CLEAN=1 ;;
        --no-open) OPEN_APP=0 ;;
        *) echo "Unknown option: $arg"; exit 1 ;;
    esac
done

if [[ "${CLEAN:-0}" == "1" ]]; then
    echo "Removing $BUILD_DIR ..."
    rm -rf "$BUILD_DIR"
fi

echo "Configuring ($BUILD_TYPE) ..."
cmake -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE="$BUILD_TYPE"

echo "Building ..."
cmake --build "$BUILD_DIR"

# CMake already copies the VST3 and Audio Unit into ~/Library/Audio/Plug-Ins,
# so there is nothing to install by hand.
ARTEFACTS="$BUILD_DIR/source/ctrlDelay_artefacts/$BUILD_TYPE"

echo
echo "Built and installed:"
echo "  VST3        ~/Library/Audio/Plug-Ins/VST3/ctrlDelay.vst3"
echo "  Audio Unit  ~/Library/Audio/Plug-Ins/Components/ctrlDelay.component"
echo "  Standalone  $ARTEFACTS/Standalone/ctrlDelay.app"
echo

if [[ "$OPEN_APP" == "1" ]]; then
    echo "Opening the standalone app ..."
    open "$ARTEFACTS/Standalone/ctrlDelay.app"
fi
